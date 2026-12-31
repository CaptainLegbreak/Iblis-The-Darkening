/* The Darkening's native code for Iblis Engine (Iblis-Engine engine/include/IblisModApi.h; docs/MODDING.md, "Native
 * mods" and "Generated levels and exits"): Diablo I's dungeon generators as the engine's level.generate behaviour
 * "darkening.dungeon".
 *
 * The generators are Devilution's own (native/devilution/Source, Sustainable Use License, see native/CHANGES.md), built
 * unchanged. This file is what Diablo I's game does around them for one level, in Devilution's order:
 *   multi.cpp NetInit:      SetRndSeed(game seed); glSeedTbl[i] = GetRndSeed() for every level
 *   quests.cpp InitQuests:  the quests (every one, the owner's ruling; Diablo left some out from glSeedTbl[15])
 *   diablo.cpp LoadLvlGFX:  the level type's megatiles (TIL)
 *   diablo.cpp CreateLevel: CreateL5Dungeon ... CreateL4Dungeon(glSeedTbl[currlevel]) and the level's triggers
 * and it hands the engine the squares (dPiece, as pillars from 0), their SOL and the stairs.
 *
 * The place's "param" is the Diablo I dungeon level (1 to 16; Hellfire's Hive 17 to 20 and Crypt 21 to 24) as
 * Hellfire 1.01 makes it, or "diablo:N" as Diablo 1.09 does (Hellfire changed the Cathedral's stairs: this library
 * is built both ways, darkening.dll with HELLFIRE and darkening_diablo.dll without, and the first hands "diablo:N" to
 * the second). Its
 * exits, by the stairs Diablo I marks: 0 up (WM_DIABPREVLVL), 1 down (WM_DIABNEXTLVL), 2 the way up to town
 * (WM_DIABTWARPUP).
 *
 * Part of the Darkening's native code: Sustainable Use License, as the code it builds on (native/LICENSE.md). */
#include "all.h"
#include "IblisModApi.h"
#include "strength.h"
#include <new>
#include <string>
#include <map>
#include <vector>
#include <algorithm>
#include <mutex>
#include <set>
#include <cstddef>

/* ---- what the generators use from the rest of Devilution's game ---- */

BYTE gbMaxPlayers = 1;
DWORD glSeedTbl[NUMLEVELS];
BOOL svgamode;
BOOL light4flag;
BOOL leveldebug;
/* Diablo's AI state (see Think): one level's squares and monsters at a time; making or filling any level overwrites
 * Diablo's globals, so that marks it stale */
struct AiState {
	int nLevelId = -1;
	unsigned int nSeed = 0;
	int nDifficulty = 0;
	std::map<unsigned int, int> aSlots;   // the engine's unit id -> monster[] slot
	std::vector<char> aPlanned;   // monster[] slots of the level's own monsters (Diablo's InitMonsters) no unit has yet
	std::vector<char> aDead;      // slots whose monster died (their squares cleared)
	int nLoads = 0;   // levels made again for thinking: many means two levels think in turn
	int nVisionX = -1, nVisionY = -1;   // the player's square whose vision dFlags holds (DoVision, see Think)
	std::map<int, unsigned long> aLastThink;   // monster[] slot -> GetTickCount at its last think, for _msquelch
	std::map<int, unsigned int> aStands;   // monster[] slot -> thinks that left it standing, for _mVar2
	std::set<int> aFadingOut;   // monster[] slots whose fade out is playing: hidden once it ends (M_DoFadeout)
};
static AiState &AiGlobals()
{
	static AiState tState;
	return tState;
}
#define gtAi AiGlobals()

#ifdef HELLFIRE
CornerStoneStruct CornerStone;
#endif
BYTE *pLightTbl;
BOOL lightflag;

/* engine.cpp's random numbers, as they are */
static int sglGameSeed;
int SeedCount;
int orgseed;
extern const int RndInc = 1;
extern const int RndMult = 0x015A4E35;

void SetRndSeed(int s)
{
	sglGameSeed = s;
	orgseed = s;
	SeedCount = 0;
}

int GetRndSeed()
{
	SeedCount++;
	sglGameSeed = RndMult * sglGameSeed + RndInc;
	return abs(sglGameSeed);
}

int random_(BYTE idx, int v)
{
	if (v <= 0)
		return 0;
	if (v < 0xFFFF)
		return (GetRndSeed() >> 16) % v;
	return GetRndSeed() % v;
}

/* Diablo's set levels as the places' "set:N" (setlvlnum N: SL_SKELKING, King Leoric's Tomb; SL_BONECHAMB, the
 * Chamber of Bone; SL_POISONWATER, the Poisoned Water Supply; SL_VILEBETRAYER, Lazarus's lair; not SL_MAZE): level
 * SET_LEVEL + N here, made as LoadSetMap makes it, its dungeon level the quest's (currlevel stays the level the way
 * in stands in, as StartNewLvl's WM_DIABSETLVL leaves it) */
enum { SET_LEVEL = 100 };
/* the cut quests' levels, past Diablo's five: 6, the Lair of the Worms (levels\l3data\lair.dun, which the finished game never
 * loads; rules/darkening/cut_quests.json). The Darkening 2's alone: 1.0 has no place that names them */
/* 7, the Butcher's Old Chamber: Belzebub's cellar (tools/belzebub_maps.py's vilepit) */
/* 8 to 10, Horazon's Sanctum, its Pit and its great hall, Belzebub's too (sanctum and hall made of its kit) */
enum { SL_WORMLAIR = 6, SL_BUTCHERCHAMBER = 7, SL_SANCTUM = 8, SL_PIT = 9, SL_SANCTUMHALL = 10,
	SL_PASSAGE = 11, SL_WOODS = 12, SL_SUNLESSSEA = 13, SL_RIVER = 14, SL_TEMPLE = 15, SL_HOUSE = 16 };   /* 11 and 12, Lights in the Wood: Belzebub's Underground Passage and Forest's Edge */
static bool IsWoods(int nSetLevel)
{
	return nSetLevel == SL_PASSAGE || nSetLevel == SL_WOODS || nSetLevel == SL_SUNLESSSEA || nSetLevel == SL_RIVER || nSetLevel == SL_TEMPLE;   /* 13, the island, 14, the River of Flame, and 15, the Temple of the Damned: laid the same way */
}
static bool IsHorazons(int nSetLevel)
{
	return nSetLevel >= SL_SANCTUM && nSetLevel <= SL_SANCTUMHALL;
}
static int ParamLevel(const char *szParam)
{
	if (strncmp(szParam, "diablo:", 7) == 0)
		szParam += 7;
	if (strncmp(szParam, "set:", 4) == 0)
		return atoi(szParam + 4) == SL_VILEBETRAYER || atoi(szParam + 4) == SL_BONECHAMB || atoi(szParam + 4) == SL_POISONWATER
		    || atoi(szParam + 4) == SL_SKELKING || atoi(szParam + 4) == SL_WORMLAIR || atoi(szParam + 4) == SL_BUTCHERCHAMBER || IsHorazons(atoi(szParam + 4))
		    || atoi(szParam + 4) == SL_HOUSE || IsWoods(atoi(szParam + 4)) ? SET_LEVEL + atoi(szParam + 4) : 0;
	return atoi(szParam);
}
static bool IsSetLevel(int nLevel)
{
	return nLevel == SET_LEVEL + SL_VILEBETRAYER || nLevel == SET_LEVEL + SL_BONECHAMB || nLevel == SET_LEVEL + SL_POISONWATER
	    || nLevel == SET_LEVEL + SL_SKELKING || nLevel == SET_LEVEL + SL_WORMLAIR || nLevel == SET_LEVEL + SL_BUTCHERCHAMBER || IsHorazons(nLevel - SET_LEVEL)
	    || nLevel == SET_LEVEL + SL_HOUSE || IsWoods(nLevel - SET_LEVEL);
}
/* 16, the sick villager's house of Pepin's errand (errands.h): the one demon in it, chosen for the player and kept by the game's seed and difficulty; the
 * house is of that demon's dungeon level */
static std::map<unsigned long long, int> &Houses()
{
	static std::map<unsigned long long, int> tHouses;
	return tHouses;
}
static int gnHouseDemon = -1;   /* of the house being made, a row of UniqMonst */
/* the dungeon level a level's monsters, items and drops are of: a set level's, its quest's (questlist _qlevel) */
static int DungeonLevel(int nLevel)
{
	if (nLevel == SET_LEVEL + SL_VILEBETRAYER)
		return 15;   /* Q_BETRAYER */
	if (nLevel == SET_LEVEL + SL_BONECHAMB)
		return 6;    /* Q_SCHAMB */
	if (nLevel == SET_LEVEL + SL_POISONWATER)
		return 2;    /* Q_PWATER */
	if (nLevel == SET_LEVEL + SL_SKELKING)
		return 3;    /* Q_SKELKING */
	if (nLevel == SET_LEVEL + SL_WORMLAIR)
		return 9;    /* the cut quest's (cut_quests.json dlvl) */
	if (nLevel == SET_LEVEL + SL_BUTCHERCHAMBER)
		return 3;
	if (IsHorazons(nLevel - SET_LEVEL))
		return 8;
	if (nLevel == SET_LEVEL + SL_SUNLESSSEA)
		return 12;
	if (nLevel == SET_LEVEL + SL_RIVER)
		return 14;
	if (nLevel == SET_LEVEL + SL_HOUSE)
		return gnHouseDemon < 0 ? 4 : UniqMonst[gnHouseDemon].mlevel;
	if (nLevel == SET_LEVEL + SL_TEMPLE)
		return 15;
	if (IsWoods(nLevel - SET_LEVEL))
		return 11;
	return nLevel;
}

/* the level's squares across and down (MAXDUNX, MAXDUNY): Diablo's 112, but for the River of Flame, whose map is twice as wide; set whenever a level's squares
 * become the ones worked on */
int gnDunSize = 112;
static void DunSizeOf(int nLevel)
{
	gnDunSize = nLevel == SET_LEVEL + SL_RIVER ? DUN_MOST : 112;
}

/* multi.cpp InitLevelType, as it is */
static int InitLevelType(int l)
{
	if (l == SET_LEVEL + SL_BONECHAMB || l == SET_LEVEL + SL_BUTCHERCHAMBER)
		return DTYPE_CATACOMBS;   /* a set level's: LoadSetMap's (questlist _qlvltype) */
	if (l == SET_LEVEL + SL_POISONWATER || l == SET_LEVEL + SL_WORMLAIR || l == SET_LEVEL + SL_PASSAGE || l == SET_LEVEL + SL_SUNLESSSEA || l == SET_LEVEL + SL_RIVER)
		return DTYPE_CAVES;
	if (l == 0 || l == SET_LEVEL + SL_WOODS)
		return DTYPE_TOWN;
	if (l == SET_LEVEL + SL_TEMPLE)
		return DTYPE_HELL;
	if (l >= 1 && l <= 4)
		return DTYPE_CATHEDRAL;
	if (l >= 5 && l <= 8)
		return DTYPE_CATACOMBS;
	if (l >= 9 && l <= 12)
		return DTYPE_CAVES;
	if (l >= 13 && l <= 16)
		return DTYPE_HELL;
	if (l >= 21 && l <= 24)
		return DTYPE_CATHEDRAL; // Crypt
	if (l >= 17 && l <= 20)
		return DTYPE_CAVES; // Hive
	return DTYPE_CATHEDRAL;
}

/* placed things (monsters, objects) and light come with D7 and the engine's own light; the layout doesn't use them */
void DoLighting(int nXPos, int nYPos, int nRadius, int Lnum) { }
BOOL delta_quest_inited(int i) { return FALSE; }   // multiplayer's quest state; single player's rules are used

const IblisEngine *gpEngine;

struct Fatal {
	char szText[256];
};

void app_fatal(const char *pszFmt, ...)
{
	Fatal tFatal;
	va_list va;
	va_start(va, pszFmt);
	vsnprintf(tFatal.szText, sizeof(tFatal.szText), pszFmt, va);
	va_end(va);
	throw tFatal;
}

BYTE *DiabloAllocPtr(DWORD dwBytes)
{
	BYTE *p = (BYTE *)malloc(dwBytes);
	if (!p)
		app_fatal("out of memory (%u bytes)", (unsigned)dwBytes);
	return p;
}

void mem_free_dbg(void *p)
{
	free(p);
}

/* Diablo I's file names, read from the Darkening's converted files: a tileset's TIL, SOL and AMP as converted
 * (data/global/darkening/art/levels/<tileset>/), its DUN layouts as tools/d1_duns.py rebuilds them from the level
 * JSON (data/global/darkening/levels/dun/<tileset>/<name>.dun). */
BYTE *LoadFileInMem(const char *pszName, DWORD *pdwFileLen)
{
	std::string sName = pszName;
	for (char &c : sName)
		c = (char)tolower((unsigned char)c);
	const size_t nSlash = sName.find('\\'), nLast = sName.rfind('\\');
	std::string sFolder = nSlash != std::string::npos && nLast > nSlash ? sName.substr(nSlash + 1, nLast - nSlash - 1) : std::string();
	const std::string sFile = sName.substr(nLast + 1);
	if (sFolder.size() > 4 && sFolder.compare(sFolder.size() - 4, 4, "data") == 0)
		sFolder.resize(sFolder.size() - 4);   // l1data -> l1, towndata -> town
	const bool bDun = sFile.size() > 4 && sFile.compare(sFile.size() - 4, 4, ".dun") == 0;
	const std::string sExt = sFile.size() > 4 ? sFile.substr(sFile.size() - 4) : std::string();
	if (sExt != ".dun" && sExt != ".til" && sExt != ".sol" && sExt != ".amp") {
		/* a monster's graphics or colours (InitMonsterGFX, InitMonsterTRN): drawn by the engine, not here; the monster
		 * code only takes pointers into them, so an empty buffer stands in */
		const DWORD nEmpty = 0x10000;
		BYTE *pEmpty = DiabloAllocPtr(nEmpty);
		memset(pEmpty, 0, nEmpty);
		if (pdwFileLen)
			*pdwFileLen = nEmpty;
		return pEmpty;
	}
	const std::string sPath = std::string("data\\global\\darkening\\") + (bDun ? "levels\\dun\\" : "art\\levels\\") + sFolder + "\\" + sFile;
	unsigned int nSize = 0;
	const void *pData = gpEngine->ReadFile(sPath.c_str(), &nSize);
	if (!pData)
		app_fatal("%s (for %s) is not in the profile's mods: build the Darkening's files with tools/build.py", sPath.c_str(), pszName);
	BYTE *pCopy = DiabloAllocPtr(nSize);
	memcpy(pCopy, pData, nSize);
	if (pdwFileLen)
		*pdwFileLen = nSize;
	return pCopy;
}

/* ---- the behaviour ---- */

static const char *TilesetFile(int nLevel, const char *szExtension, char *szBuffer, size_t nBuffer)
{
	const char *szSet;
	switch (InitLevelType(nLevel)) {
	case DTYPE_CATHEDRAL:
		szSet = nLevel < 21 || IsSetLevel(nLevel) ? "Levels\\L1Data\\L1" : "NLevels\\L5Data\\L5";
		break;
	case DTYPE_CATACOMBS:
		szSet = "Levels\\L2Data\\L2";
		break;
	case DTYPE_CAVES:
		szSet = nLevel < 17 || IsSetLevel(nLevel) ? "Levels\\L3Data\\L3" : "NLevels\\L6Data\\L6";
		break;
	case DTYPE_TOWN:
		szSet = "Levels\\TownData\\Town";
		break;
	default:
		szSet = "Levels\\L4Data\\L4";
		break;
	}
	snprintf(szBuffer, nBuffer, "%s.%s", szSet, szExtension);
	return szBuffer;
}

/* The Strange Map (a cut quest, The Darkening 2's) has no level of its own: its pack has this file */
int DarkeningStrangeMapOn()
{
	static int nOn = -1;
	if (nOn < 0) {
		unsigned int nSize = 0;
		nOn = gpEngine->ReadFile("data\\darkening\\strange_map.txt", &nSize) != 0;
	}
	return nOn;
}

/* setmaps.cpp AddVileObjs: the lair's magic circles' map ranges (ObjIndex: devilution_stubs.cpp) */
static void AddVileObjs()
{
	SetObjMapRange(ObjIndex(26, 45), 1, 1, 9, 10, 1);
	SetObjMapRange(ObjIndex(45, 46), 11, 1, 20, 10, 2);
	SetObjMapRange(ObjIndex(35, 36), 7, 11, 13, 18, 3);
}

/* setmaps.cpp DRLG_SetMapTrans: the set level's transparency regions (dTransVal), from the .DUN's fourth layer */
static void SetMapTrans(const char *sFileName)
{
	BYTE *pLevelMap = LoadFileInMem(sFileName, NULL);
	BYTE *d = pLevelMap + 2;
	int x = pLevelMap[0];
	int y = *d;
	DWORD dwOffset = (x * y + 1) * 2;
	x <<= 1;
	y <<= 1;
	dwOffset += 3 * x * y * 2;
	d += dwOffset;
	for (int j = 0; j < y; j++) {
		for (int i = 0; i < x; i++) {
			dTransVal[16 + i][16 + j] = *d;
			d += 2;
		}
	}
	mem_free_dbg(pLevelMap);
}

/* pLevelPieces' micros (MakeLevel's comment below): the set levels' doors need them as they are made too */
static WORD gaLevelPieces[16 * 4096];
int AddMonsterType(int type, int placeflag);   /* monster.cpp's own, which its header doesn't declare */
void PlaceUniqueMonst(int uniqindex, int miniontype, int bosspacksize);
void PlaceMonster(int i, int mtype, int x, int y);
bool DarkeningHavenDoor(int nX, int nY);   /* below */
bool DarkeningHavenOpen(unsigned int nSeed, int nSet);
BOOL MonstPlace(int xp, int yp);

/* The Butcher's Old Chamber: Belzebub's cellar as a set level is made (the Chamber of Bone's way). The map has no monsters: the
 * owner's (2026-12-02), Night Clan goat men and archers with Black Death zombies, are set here, none within 9 squares of the
 * portal in nor in the great room: there, among bodies on their stakes, the Butcher himself waits, stronger than in his room on level
 * 2 (owner, 2026-12-29; tools/old_butcher.py, ButcherBlow below). Counts and places are ours. */
static void CreateButcherChamber()
{
	static BYTE kRooms[] = { 39, 26, 57, 47,  45, 56, 54, 68,  26, 48, 36, 60,  62, 42, 71, 60,  62, 61, 71, 68 };
	static BYTE kHall[] = { 37, 48, 61, 55,  37, 56, 44, 60,  55, 56, 61, 60 };
	LoadPreL2Dungeon("Levels\\L2Data\\Bz_VilePit.DUN", 48, 64);
	LoadL2Dungeon("Levels\\L2Data\\Bz_VilePit.DUN", 48, 64);
	DRLG_AreaTrans(sizeof(kHall) / 4, kHall);
	DRLG_ListTrans(sizeof(kRooms) / 4, kRooms);
	pLevelPieces = (BYTE *)gaLevelPieces;
	AddL2Objs(0, 0, MAXDUNX, MAXDUNY);
	FillSolidBlockTbls();
	static const int kBodies[5][3] = { { OBJ_TORTURE1, 44, 34 }, { OBJ_TORTURE2, 52, 32 }, { OBJ_TORTURE3, 48, 30 }, { OBJ_TORTURE4, 43, 40 }, { OBJ_TORTURE5, 53, 39 } };
	for (const auto &b : kBodies)
		if (!nSolidTable[dPiece[b[1]][b[2]]] && dObject[b[1]][b[2]] == 0)
			AddObject(b[0], b[1], b[2]);
	static const int kKinds[3][2] = { { MT_GGOATMC, 5 }, { MT_GGOATBW, 3 }, { MT_YZOMBIE, 4 } };
	const int nButcher = AddMonsterType(MT_CLEAVER, PLACE_SCATTER);
	for (int y = 36, bSet = 0; y < 42 && !bSet; y++)
		if (MonstPlace(47, y)) {
			PlaceMonster(nummonsters++, nButcher, 47, y);
			bSet = 1;
		}
	for (const auto &k : kKinds) {
		const int nType = AddMonsterType(k[0], PLACE_SCATTER);
		for (int n = 0, nTry = 0; n < k[1] && nTry < 4000; nTry++) {
			const int x = 26 + random_(0, 46), y = 26 + random_(0, 43);
			if (dTransVal[x][y] == 0 || (abs(x - 48) < 9 && abs(y - 64) < 9) || (x >= 39 && x <= 59 && y <= 47) || dObject[x][y] || !MonstPlace(x, y))
				continue;
			PlaceMonster(nummonsters, nType, x, y);
			nummonsters++;
			n++;
		}
	}
	numtrigs = 0;
}

/* n of a monster type on free squares of the made level, none within 8 squares of nX, nY (where one comes in) */
static void Scatter(int nMonster, int nCount, int nAwayX, int nAwayY)
{
	const int nType = AddMonsterType(nMonster, PLACE_SCATTER);
	for (int n = 0, nTry = 0; n < nCount && nTry < 6000; nTry++) {
		const int x = 16 + random_(0, 80), y = 16 + random_(0, 80);
		if (dTransVal[x][y] == 0 || dPiece[x][y] == 0 || (abs(x - nAwayX) < 9 && abs(y - nAwayY) < 9) || dObject[x][y] || !MonstPlace(x, y))
			continue;
		PlaceMonster(nummonsters++, nType, x, y);
		n++;
	}
}
/* a unique of Diablo's on the free square nearest nX, nY, alone */
static void SetBoss(const char *szName, int nX, int nY)
{
	for (int u = 0; UniqMonst[u].mtype != -1; u++) {
		if (strcmp(UniqMonst[u].mName, szName))
			continue;
		const int nType = AddMonsterType(UniqMonst[u].mtype, PLACE_UNIQUE);
		for (int r = 0; r < 6; r++)
			for (int y = nY - r; y <= nY + r; y++)
				for (int x = nX - r; x <= nX + r; x++)
					if (MonstPlace(x, y)) {
						PlaceMonster(nummonsters, nType, x, y);
						monster[nummonsters]._uniqtype = u + 1;
						monster[nummonsters]._mAi = UniqMonst[u].mAi;
						nummonsters++;
						return;
					}
		return;
	}
}
/* the sick villager's house (our own map, tools/d1_duns.py HOUSE, on the Cathedral's tiles): the front room with the door out in its far wall, a door in the
 * wall between, and the demon behind it. The door out is a way (exit 0), not a door of Diablo's that opens */
static void CreateHouse()
{
	static BYTE kRooms[] = { 17, 17, 30, 24, 17, 25, 30, 34 };   /* each with the walls that stand before it */
	pLevelPieces = (BYTE *)gaLevelPieces;
	LoadPreL1Dungeon("Levels\\L1Data\\Dk_House.DUN", 23, 18);
	LoadL1Dungeon("Levels\\L1Data\\Dk_House.DUN", 23, 18);
	DRLG_ListTrans(sizeof(kRooms) / 4, kRooms);
	FillSolidBlockTbls();
	AddL1Objs(0, 18, MAXDUNX, MAXDUNY);
	static const int kThings[][3] = { { OBJ_BARREL, 28, 17 }, { OBJ_BARREL, 29, 17 }, { OBJ_BARREL, 29, 18 }, { OBJ_CANDLE2, 18, 18 }, { OBJ_BOOKSTAND, 18, 22 },
		{ OBJ_CANDLE2, 18, 26 }, { OBJ_CANDLE2, 28, 32 }, { OBJ_DECAP, 20, 29 }, { OBJ_BARREL, 28, 26 }, { OBJ_CHEST1, 18, 32 } };
	for (const auto &t : kThings)
		if (!nSolidTable[dPiece[t[1]][t[2]]] && dObject[t[1]][t[2]] == 0)
			AddObject(t[0], t[1], t[2]);
	if (gnHouseDemon >= 0)
		SetBoss(UniqMonst[gnHouseDemon].mName, 22, 30);
	numtrigs = 0;
}
/* Horazon's Sanctum (docs/CUT_QUESTS.md): the walkways, the Pit and the great hall, Belzebub's (tools/belzebub_maps.py), on the
 * Cathedral's tiles. What a map leaves empty is the dark: no piece, and nobody walks there. Every square one can walk is of one see-through
 * region with the walls about it. The books are Diablo's Books of Blood, which open and do nothing of themselves: what each says, the
 * lever and the doors of the haven are darkening_quests.cpp's. The monsters and all places are ours */
static void CreateHorazons()
{
	static const char *const kMaps[3] = { "Levels\\L1Data\\Bz_Sanctum.DUN", "Levels\\L1Data\\Bz_Pit.DUN", "Levels\\L1Data\\Bz_Hall.DUN" };
	const char *szMap = kMaps[setlvlnum - SL_SANCTUM];
	pLevelPieces = (BYTE *)gaLevelPieces;
	LoadPreL1Dungeon(szMap, 50, 50);
	LoadL1Dungeon(szMap, 50, 50);
	FillSolidBlockTbls();
	if (setlvlnum != SL_PIT) {
		BYTE *pMap = LoadFileInMem(szMap, NULL);
		for (int x = 0; x < MAXDUNX; x++)
			for (int y = 0; y < MAXDUNY; y++) {
				const int i = (x - 16) >> 1, j = (y - 16) >> 1;
				if (x < 16 || y < 16 || i >= pMap[0] || j >= pMap[2] || !pMap[4 + 2 * (i + j * pMap[0])])
					dPiece[x][y] = 0;
			}
		mem_free_dbg(pMap);
	}
	nSolidTable[0] = TRUE;
	for (int x = 1; x < MAXDUNX - 1; x++)
		for (int y = 1; y < MAXDUNY - 1; y++)
			for (int k = 0; k < 9 && !dTransVal[x][y]; k++)
				if (dPiece[x][y] && dPiece[x + k % 3 - 1][y + k / 3 - 1] && !nSolidTable[dPiece[x + k % 3 - 1][y + k / 3 - 1]])
					dTransVal[x][y] = 1;
	AddL1Objs(0, 0, MAXDUNX, MAXDUNY);
	if (setlvlnum == SL_SANCTUM) {
		AddObject(OBJ_BLOODBOOK, 58, 78);   /* the warning */
		AddObject(OBJ_BLOODBOOK, 24, 65);   /* the Golem's */
		AddObject(OBJ_BLOODBOOK, 83, 44);   /* the Creature of Flame's */
		AddObject(OBJ_BLOODBOOK, 35, 27);   /* the journal */
		AddObject(OBJ_LEVER, 82, 27);
		Scatter(MT_STALKER, 9, 54, 84);
		Scatter(MT_BLINK, 10, 54, 84);
		Scatter(MT_XSKELSD, 7, 54, 84);
	} else if (setlvlnum == SL_PIT) {
		SetBoss("Blacktongue", 45, 47);
		Scatter(MT_XSKELSD, 11, 22, 48);
		Scatter(MT_XSKELBW, 8, 22, 48);
	} else {
		AddObject(OBJ_BLOODBOOK, 48, 58);   /* the names */
		AddObject(OBJ_CHEST3, 73, 64);
		AddObject(OBJ_DECAP, 70, 63);       /* what is left of him */
		Scatter(MT_STALKER, 8, 42, 82);
		Scatter(MT_GARGOYLE, 6, 42, 82);
	}
	numtrigs = 0;
}

/* Lights in the Wood (docs/CUT_QUESTS.md): Belzebub's two maps (tools/belzebub_maps.py), each 48 by 48 megatiles where Diablo's dungeon[] has
 * 40, so the squares are laid here and dungeon[] (the automap's) gets the 40 by 40 all that can be walked lies in. In the woods the heap
 * of rocks at the east edge is opened as Diablo opens the town's way to the Caves (tools/convert_levels.py's "caves"). Monsters stand only where one
 * can walk to from the way in; they, Andariel's place and the dead are ours */
void ClrAllObjects();   /* objects.cpp */
static void SunlessSea();
static void RiverOfFlame();
static void TempleOfTheDamned();
static bool IsDoorPiece(int nLevelType, int nPiece);
void AddL3Objs(int x1, int y1, int x2, int y2);
enum { RIVER_MEGA = (DUN_MOST - 16) / 2 };   /* the River's own megatiles for the automap: dungeon[] holds 40 by 40 */
static BYTE gaRiverMega[RIVER_MEGA][RIVER_MEGA];
static void CreateWoods()
{
	const bool bWoods = setlvlnum == SL_WOODS, bRiver = setlvlnum == SL_RIVER, bSea = setlvlnum == SL_SUNLESSSEA, bTemple = setlvlnum == SL_TEMPLE;
	const int nX0 = bRiver ? 10 : bSea ? 12 : bWoods ? 5 : 2, nY0 = bRiver ? 12 : bSea ? 12 : bWoods ? 3 : 4;   /* dungeon[]'s first megatile of the map's */
	pLevelPieces = (BYTE *)gaLevelPieces;
	memset(dPiece, 0, sizeof(dPiece));
	memset(dungeon, 0, sizeof(dungeon));
	memset(dTransVal, 0, sizeof(dTransVal));
	memset(dObject, 0, sizeof(dObject));   /* what LoadL3Dungeon's InitDungeon clears: a level is made more than once */
	memset(dMonster, 0, sizeof(dMonster));
	memset(dFlags, 0, sizeof(dFlags));
	memset(dPlayer, 0, sizeof(dPlayer));
	memset(dItem, 0, sizeof(dItem));
	WORD *pMap = (WORD *)LoadFileInMem(bTemple ? "Levels\\L4Data\\Bz_Temple1.DUN" : bWoods ? "Levels\\TownData\\Bz_Forest48x48.DUN" : bSea ? "Levels\\L3Data\\Bz_IosSisl.DUN" : bRiver ? "Levels\\L3Data\\Bz_RofO96x96.DUN" : "Levels\\L3Data\\Bz_TunnelO48x48.DUN", NULL);
	const int nW = pMap[0], nH = pMap[1];
	for (int j = 0; j < nH; j++)
		for (int i = 0; i < nW; i++) {
			const int nTile = bSea && !pMap[2 + i + j * nW] ? 33 : bRiver && !pMap[2 + i + j * nW] ? 8 : pMap[2 + i + j * nW], x = 16 + 2 * (i - nX0), y = 16 + 2 * (j - nY0);
			if (nTile <= 0 || x < 0 || y < 0 || x + 1 >= MAXDUNX || y + 1 >= MAXDUNY)
				continue;
			const WORD *pTile = (const WORD *)&pMegaTiles[(nTile - 1) * 8];
			for (int k = 0; k < 4; k++)
				dPiece[x + (k & 1)][y + (k >> 1)] = pTile[k] + 1;
			if (i >= nX0 && j >= nY0 && i < nX0 + DMAXX && j < nY0 + DMAXY)
				dungeon[i - nX0][j - nY0] = (BYTE)(bWoods && nTile > 255 ? 255 : nTile);
			if (bRiver && i >= nX0 && j >= nY0 && i < nX0 + RIVER_MEGA && j < nY0 + RIVER_MEGA)
				gaRiverMega[i - nX0][j - nY0] = (BYTE)nTile;
		}
	mem_free_dbg(pMap);
	if (bWoods) {
		static const int kMouth[2][4] = { { 1209, 1211, 1205, 1207 }, { 1210, 1212, 1206, 1208 } };
		for (int x = 0; x < 2; x++)
			for (int y = 0; y < 4; y++)
				dPiece[78 + x][26 + y] = kMouth[x][y] + 1;
	}
	FillSolidBlockTbls();
	nSolidTable[0] = TRUE;
	std::vector<std::pair<int, int>> aGo;
	aGo.push_back(bTemple ? std::make_pair(32, 81) : bRiver ? std::make_pair(19, 130) : bSea ? std::make_pair(23, 23) : bWoods ? std::make_pair(80, 29) : std::make_pair(25, 88));
	while (!aGo.empty()) {
		const int x = aGo.back().first, y = aGo.back().second;
		aGo.pop_back();
		if (x < 1 || y < 1 || x >= MAXDUNX - 1 || y >= MAXDUNY - 1 || dTransVal[x][y] || (nSolidTable[dPiece[x][y]] && !(bRiver && IsDoorPiece(DTYPE_CAVES, dPiece[x][y]))))
			continue;
		dTransVal[x][y] = 1;
		for (int k = 0; k < 9; k++)
			aGo.push_back(std::make_pair(x + k % 3 - 1, y + k / 3 - 1));
	}
	numtrigs = 0;
	ClrAllObjects();   /* as SetMapObjects begins: the list of free places, empty in a process that has made no level yet */
	AddMonsterType(MT_GOLEM, PLACE_SPECIAL);   /* the players' golems have the first four places, as SetMapMonsters gives them */
	for (int i = 0; i < MAX_PLRS; i++)
		AddMonster(1, 0, 0, 0, FALSE);
	if (bSea) {
		SunlessSea();
		return;
	}
	if (bRiver) {
		RiverOfFlame();
		return;
	}
	if (bTemple) {
		TempleOfTheDamned();
		return;
	}
	if (!bWoods) {
		Scatter(MT_SUCCUBUS, 7, 24, 87);
		Scatter(MT_BMAGMA, 9, 24, 87);
		Scatter(MT_RACID, 6, 24, 87);
		return;
	}
	static const int kDead[4][2] = { { 21, 25 }, { 28, 31 }, { 22, 33 }, { 31, 24 } };
	for (const auto &d : kDead)
		if (dTransVal[d[0]][d[1]] && dObject[d[0]][d[1]] == 0)
			AddObject(OBJ_DECAP, d[0], d[1]);
	SetBoss("Witchfire the Unholy", 25, 28);   /* her mind and place in Diablo's tables; the monster is tools/old_butcher.py's andariel */
	const int nMaid = AddMonsterType(MT_SUCCUBUS, PLACE_SCATTER);
	static const int kMaids[4][2] = { { 20, 28 }, { 30, 28 }, { 25, 23 }, { 26, 34 } };
	for (const auto &m : kMaids)
		for (int k = 0, bSet = 0; k < 9 && !bSet; k++) {
			const int x = m[0] + k % 3 - 1, y = m[1] + k / 3 - 1;
			if (!dTransVal[x][y] || dObject[x][y] || !MonstPlace(x, y))
				continue;
			PlaceMonster(nummonsters++, nMaid, x, y);
			bSet = 1;
		}
	Scatter(MT_SUCCUBUS, 8, 79, 27);
	Scatter(MT_GLOOM, 12, 79, 27);
	Scatter(MT_HORNED, 9, 79, 27);
}

/* the Island of the Sunless Sea: on the great ring of land in the north, where the watchmen healed, two fountains, the chest and Diablo's unused
 * angels, and no monster; on the way there, along the spits of land, the caves' of the depth */
static void SunlessSea()
{
	const auto Put = [](int nType, int nX, int nY) {
		for (int r = 0; r < 3; r++)
			for (int y = nY - r; y <= nY + r; y++)
				for (int x = nX - r; x <= nX + r; x++)
					if (dTransVal[x][y] && dObject[x][y] == 0) {
						AddObject(nType, x, y);
						return;
					}
	};
	Put(OBJ_CHEST3, 23, 23);
	Put(OBJ_BLOODFTN, 20, 26);
	Put(OBJ_PURIFYINGFTN, 26, 20);
	static const int kAngels[6][2] = { { 19, 19 }, { 27, 27 }, { 12, 23 }, { 23, 12 }, { 23, 35 }, { 35, 23 } };
	for (const auto &a : kAngels)
		Put(OBJ_ANGEL, a[0], a[1]);
	static const int kKinds[3][2] = { { MT_FROSTC, 10 }, { MT_STORM, 9 }, { MT_NSNAKE, 9 } };
	for (const auto &k : kKinds) {
		const int nType = AddMonsterType(k[0], PLACE_SCATTER);
		for (int n = 0, nTry = 0; n < k[1] && nTry < 9000; nTry++) {
			const int x = 2 + random_(0, 106), y = 2 + random_(0, 102);
			if (!dTransVal[x][y] || (x < 46 && y < 46) || (abs(x - 93) < 10 && abs(y - 90) < 10) || dObject[x][y] || !MonstPlace(x, y))
				continue;
			PlaceMonster(nummonsters++, nType, x, y);
			n++;
		}
	}
}
/* the River of Flame: his gates; demons of fire on the way, none near where one comes in, and four Balrogs before the forge's pen. The kinds, how many
 * and the guard are ours */
static void RiverOfFlame()
{
	AddL3Objs(0, 0, MAXDUNX, MAXDUNY);
	static const int kGuard[4][2] = { { 141, 38 }, { 156, 38 }, { 145, 41 }, { 153, 41 } };
	const int nBalrog = AddMonsterType(MT_BALROG, PLACE_SCATTER);
	for (const auto &g : kGuard)
		for (int k = 0; k < 9; k++) {
			const int x = g[0] + k % 3 - 1, y = g[1] + k / 3 - 1;
			if (!dTransVal[x][y] || dObject[x][y] || !MonstPlace(x, y))
				continue;
			PlaceMonster(nummonsters++, nBalrog, x, y);
			break;
		}
	static const int kKinds[4][2] = { { MT_WMAGMA, 16 }, { MT_DOOMFIRE, 16 }, { MT_SOLBRNR, 12 }, { MT_VTEXLRD, 6 } };
	for (const auto &k : kKinds) {
		const int nType = AddMonsterType(k[0], PLACE_SCATTER);
		for (int n = 0, nTry = 0; n < k[1] && nTry < 20000; nTry++) {
			const int x = 2 + random_(0, MAXDUNX - 4), y = 2 + random_(0, MAXDUNY - 4);
			if (!dTransVal[x][y] || (abs(x - 19) < 14 && abs(y - 130) < 14) || (x > 138 && y < 40) || dObject[x][y] || !MonstPlace(x, y))
				continue;
			PlaceMonster(nummonsters++, nType, x, y);
			n++;
		}
	}
}
/* the Temple of the Damned: Izual on the pentagram in its middle, alone in his hall; the hell's of the depth in the rest, none near where one comes in.
 * The kinds and how many are ours */
static void TempleOfTheDamned()
{
	static const int kKinds[4][2] = { { MT_RBLACK, 12 }, { MT_CABALIST, 9 }, { MT_HLSPWN, 12 }, { MT_SOLBRNR, 9 } };
	for (const auto &k : kKinds) {
		const int nType = AddMonsterType(k[0], PLACE_SCATTER);
		for (int n = 0, nTry = 0; n < k[1] && nTry < 9000; nTry++) {
			const int x = 2 + random_(0, 108), y = 2 + random_(0, 108);
			if (!dTransVal[x][y] || (abs(x - 32) < 12 && abs(y - 81) < 12) || (abs(x - 61) < 14 && abs(y - 47) < 14) || dObject[x][y] || !MonstPlace(x, y))
				continue;
			PlaceMonster(nummonsters++, nType, x, y);
			n++;
		}
	}
}
/* The Fallen Angel's store of barrels on dungeon level 15: the middle of three by three plain floor megatiles or more, away from the stairs, where the
 * finished level has them; 0 when it is no such level. The barrels are the quest's to lay (darkening_quests.cpp), by their squares from the middle */
extern const int kBarrels[8][2] = { { -2, -2 }, { 0, -2 }, { 2, -2 }, { 2, 0 }, { 2, 2 }, { 0, 2 }, { -2, 2 }, { -2, 0 } };
extern const BYTE L4BTYPES[140];   /* drlg_l4.cpp */
static int BarrelStore(int *pnX, int *pnY)
{
	if (setlevel || currlevel != 15 || gpEngine->LevelIdByName("Darkening - The Temple of the Damned") <= 0)
		return 0;
	/* the roomiest place there is; then with the floor's own variants that can be walked on, and then nearer the stairs: some level 15s have no better */
	for (int nPass = 0; nPass < 5; nPass++) {
		const int nSize = nPass < 3 ? 5 - nPass : 3, nAway = nPass < 4 ? 9 : 5;
		for (int n = 0; n < 32 * 32; n++) {
			const int i = 3 + (n * 7 + 11) % 1024 % 32, j = 3 + (n * 7 + 11) % 1024 / 32;
			bool bOpen = i + nSize < 38 && j + nSize < 38;
			for (int k = 0; k < nSize * nSize && bOpen; k++) {
				const int a = i + k % nSize, b = j + k / nSize;
				bOpen = dungeon[a][b] == 6 || (nPass > 2 && dungeon[a][b] < 140 && L4BTYPES[dungeon[a][b]] == 6);
				for (int c = 0; c < 4 && bOpen && nPass > 2; c++)
					bOpen = !nSolidTable[dPiece[16 + 2 * a + (c & 1)][16 + 2 * b + (c >> 1)]];
			}
			const int nX = 16 + 2 * i + nSize, nY = 16 + 2 * j + nSize;
			for (int t = 0; t < numtrigs && bOpen; t++)
				bOpen = abs(trigs[t]._tx - nX) > nAway || abs(trigs[t]._ty - nY) > nAway;
			if (!bOpen)
				continue;
			*pnX = nX;
			*pnY = nY;
			return nSize;
		}
	}
	return 0;
}
extern int gnForgeRoomX, gnForgeRoomY, gnCaveChamberX, gnCaveChamberY;
const BYTE *DarkeningCaveChamber();
extern const int kSeaStones[4][2], kForgeStones[3][2], kForgeLever[2];
/* whether one of the cut quests' own objects or portals on the level comes on the square or beside it: Diablo's own object there would stand in it */
static bool QuestSquare(int nX, int nY)
{
	const auto Near = [&](int x, int y) { return abs(x - nX) <= 1 && abs(y - nY) <= 1; };
	int x, y;
	if (setlevel)
		return false;
	if (BarrelStore(&x, &y))
		return abs(x - nX) <= 3 && abs(y - nY) <= 3;
	if (currlevel == 12 && DarkeningCaveChamber()) {
		x = 32 + 2 * gnCaveChamberX, y = 21 + 2 * gnCaveChamberY;
		for (const auto &a : kSeaStones)
			if (Near(x + a[0], y + a[1]))
				return true;
		return Near(x, y);
	}
	if (currlevel == 14 && gpEngine->LevelIdByName("Darkening - The River of Flame") > 0) {
		x = 25 + 2 * gnForgeRoomX, y = 21 + 2 * gnForgeRoomY;
		for (const auto &a : kForgeStones)
			if (Near(x + a[0], y + a[1]))
				return true;
		return Near(x, y) || Near(x + kForgeLever[0], y + kForgeLever[1]);
	}
	return false;
}
/* the room of the lever on dungeon level 14 for drlg_l4.cpp: Belzebub's hfent, the 8 by 11 of it that aren't plain floor. Freed by DRLG_FreeL4SP */
WORD *DarkeningForgeRoom()
{
	if (setlevel || currlevel != 14 || gpEngine->LevelIdByName("Darkening - The River of Flame") <= 0)
		return NULL;
	WORD *pMap = (WORD *)LoadFileInMem("Levels\\L4Data\\Bz_HfEnt.DUN", NULL);
	const int nW = pMap[0];
	for (int j = 0; j < 11; j++)   /* shortened in place: every row moves towards the start */
		for (int i = 0; i < 8; i++)
			pMap[2 + i + j * 8] = pMap[2 + i + j * nW];
	pMap[0] = 8;
	pMap[1] = 11;
	return pMap;
}
extern int gnForgeRoomX, gnForgeRoomY;
/* the chamber's megatiles for drlg_l3.cpp */
const BYTE *DarkeningCaveChamber()
{
	static BYTE aChamber[100];
	if (setlevel || currlevel != 12 || gpEngine->LevelIdByName("Darkening - Island of the Sunless Sea") <= 0)
		return NULL;
	WORD *pMap = (WORD *)LoadFileInMem("Levels\\L3Data\\Bz_IosSent.DUN", NULL);
	for (int i = 0; i < 100; i++)
		aChamber[i] = (BYTE)pMap[2 + i];
	mem_free_dbg(pMap);
	return aChamber;
}
extern int gnCaveChamberX, gnCaveChamberY;
static bool InCaveChamber(int x, int y)
{
	return !setlevel && currlevel == 12 && DarkeningCaveChamber() && x >= 16 + 2 * gnCaveChamberX && x < 36 + 2 * gnCaveChamberX
	    && y >= 16 + 2 * gnCaveChamberY && y < 36 + 2 * gnCaveChamberY;
}

/* whether level 12's stairs down, the chamber's four stones and its cave mouth can all be walked to from the stairs up; doors count as open */
static bool IsDoorPiece(int nLevelType, int nPiece);
static bool ChamberReached()
{
	static BYTE aSeen[DUN_MOST][DUN_MOST];
	memset(aSeen, 0, sizeof(aSeen));
	FillSolidBlockTbls();
	const auto Open = [](int x, int y) { return x > 0 && y > 0 && x < MAXDUNX - 1 && y < MAXDUNY - 1 && dPiece[x][y] && (!nSolidTable[dPiece[x][y]] || IsDoorPiece(leveltype, dPiece[x][y])); };
	std::vector<std::pair<int, int>> aGo;
	int nDownX = 0, nDownY = 0;
	for (int t = 0; t < numtrigs; t++) {
		if (trigs[t]._tmsg == WM_DIABPREVLVL)
			for (int k = 0; k < 25; k++)
				aGo.push_back(std::make_pair(trigs[t]._tx + k % 5 - 2, trigs[t]._ty + k / 5 - 2));
		else if (trigs[t]._tmsg == WM_DIABNEXTLVL && !InCaveChamber(trigs[t]._tx, trigs[t]._ty))
			nDownX = trigs[t]._tx, nDownY = trigs[t]._ty;
	}
	while (!aGo.empty()) {
		const int x = aGo.back().first, y = aGo.back().second;
		aGo.pop_back();
		if (!Open(x, y) || aSeen[x][y])
			continue;
		aSeen[x][y] = 1;
		for (int k = 0; k < 9; k++)
			aGo.push_back(std::make_pair(x + k % 3 - 1, y + k / 3 - 1));
	}
	const int nX = 16 + 2 * gnCaveChamberX, nY = 16 + 2 * gnCaveChamberY;
	bool bDown = false;
	for (int k = 0; k < 25 && nDownX > 2 && nDownY > 2; k++)
		bDown = bDown || aSeen[nDownX + k % 5 - 2][nDownY + k / 5 - 2];
	return bDown && aSeen[nX + 18][nY + 6] && aSeen[nX + 7][nY + 10] && aSeen[nX + 12][nY + 17];
}

/* setmaps.cpp LoadSetMap for SL_VILEBETRAYER (the quest's state is the player's: its _qvar2 waits for the quests),
 * after InitLevelMonsters as LoadGameLevel has it: Vile2.DUN's monsters and objects come with it (LoadL1Dungeon's
 * SetMapMonsters, SetMapObjects: Lazarus, Red Vex, Black Jade) */
static void CreateSetLevel(int nLevel)
{
	char szName[64];
	setlevel = TRUE;
	setlvlnum = nLevel - SET_LEVEL;
	currlevel = DungeonLevel(nLevel);
	leveltype = InitLevelType(nLevel);
	if (pMegaTiles)
		mem_free_dbg(pMegaTiles);
	pMegaTiles = LoadFileInMem(TilesetFile(nLevel, "TIL", szName, sizeof(szName)), NULL);
	InitLevelMonsters();
	if (setlvlnum == SL_SKELKING) {
		/* LoadSetMap's SL_SKELKING: SklKng1 as the level was, SklKng2 over it (its monsters and objects with it), the
		 * trans lists, AddL1Objs, AddSKingObjs's map ranges, InitSKingTriggers (the way back, below); the quest's ACTIVE
		 * is darkening_quests.cpp's. King Leoric stands at 35,47 (InitMonsters, PlaceUniqueMonst). */
		static BYTE kTrans1[] = { 19, 47, 26, 55, 26, 49, 30, 53 };
		static BYTE kTrans2[] = { 33, 19, 47, 29, 37, 29, 43, 39 };
		static BYTE kTrans3[] = { 27, 53, 35, 61, 27, 35, 34, 42, 45, 35, 53, 43, 45, 53, 53, 61, 31, 39, 49, 57 };
		static BYTE kTrans4[] = { 49, 45, 58, 51, 57, 31, 62, 37, 63, 31, 69, 40, 59, 41, 73, 55, 63, 55, 69, 65, 73, 45, 78, 51, 79, 43, 89, 53 };
		pLevelPieces = (BYTE *)gaLevelPieces;
		LoadPreL1Dungeon("Levels\\L1Data\\SklKng1.DUN", 83, 45);
		LoadL1Dungeon("Levels\\L1Data\\SklKng2.DUN", 83, 45);
		DRLG_AreaTrans(sizeof(kTrans1) / 4, kTrans1);
		DRLG_ListTrans(sizeof(kTrans2) / 4, kTrans2);
		DRLG_AreaTrans(sizeof(kTrans3) / 4, kTrans3);
		DRLG_ListTrans(sizeof(kTrans4) / 4, kTrans4);
		AddL1Objs(0, 0, MAXDUNX, MAXDUNY);
		SetObjMapRange(ObjIndex(64, 34), 20, 7, 23, 10, 1);
		SetObjMapRange(ObjIndex(64, 59), 20, 14, 21, 16, 2);
		SetObjMapRange(ObjIndex(27, 37), 8, 1, 15, 11, 3);
		SetObjMapRange(ObjIndex(46, 35), 8, 1, 15, 11, 3);
		SetObjMapRange(ObjIndex(49, 53), 8, 1, 15, 11, 3);
		SetObjMapRange(ObjIndex(27, 53), 8, 1, 15, 11, 3);
		numtrigs = 0;
		return;
	}
	if (setlvlnum == SL_POISONWATER) {
		/* LoadSetMap's SL_POISONWATER: Foulwatr.DUN as the level was and over it (its monsters with it), the foul
		 * palette (the place's), InitPWaterTriggers (the way back, below); the quest's ACTIVE is darkening_quests.cpp's */
		pLevelPieces = (BYTE *)gaLevelPieces;
		LoadPreL3Dungeon("Levels\\L3Data\\Foulwatr.DUN", 19, 50);
		LoadL3Dungeon("Levels\\L3Data\\Foulwatr.DUN", 20, 50);
		numtrigs = 0;
		return;
	}
	if (setlvlnum == SL_WORMLAIR) {
		/* as LoadSetMap makes the Poisoned Water. The map's 94 and 95 are the Wyrm and the Cave Slug: Diablo's table has the
		 * Cave Viper and the Fire Drake there now, as the worms were cut and the numbers moved on. Warmaggot the Mad, whom no
		 * level of the finished game has, lies in the far nest with the chest behind him (both places are ours) */
		pLevelPieces = (BYTE *)gaLevelPieces;
		LoadPreL3Dungeon("Levels\\L3Data\\Lair.DUN", 0, 0);
		const auto n94 = MonstConvTbl[93], n95 = MonstConvTbl[94];
		MonstConvTbl[93] = MT_WYRM;
		MonstConvTbl[94] = MT_CAVSLUG;
		LoadL3Dungeon("Levels\\L3Data\\Lair.DUN", 0, 0);
		MonstConvTbl[93] = n94;
		MonstConvTbl[94] = n95;
		FillSolidBlockTbls();
		for (int u = 0; UniqMonst[u].mtype != -1; u++) {
			if (strcmp(UniqMonst[u].mName, "Warmaggot the Mad"))
				continue;
			AddMonsterType(UniqMonst[u].mtype, PLACE_UNIQUE);
			const int m = nummonsters;
			PlaceUniqueMonst(u, 0, 0);
			if (nummonsters == m + 1 && dMonster[31][35] == 0) {
				MonsterStruct &t = monster[m];
				dMonster[t._mx][t._my] = 0;
				t._mx = t._moldx = t._mfutx = 31;
				t._my = t._moldy = t._mfuty = 35;
				dMonster[31][35] = m + 1;
			}
			break;
		}
		AddObject(OBJ_CHEST3, 30, 33);
		numtrigs = 0;
		return;
	}
	if (setlvlnum == SL_BONECHAMB) {
		/* LoadSetMap's SL_BONECHAMB: Bonecha2 as it was, Bonecha1 over it (its skeletons and objects with it),
		 * AddL2Objs, AddSChamObjs's two levers and their ranges, InitSChambTriggers (the way back, below) */
		static BYTE kTrans1[] = { 43, 19, 50, 26, 51, 19, 59, 26, 35, 27, 42, 34, 43, 27, 49, 34, 50, 27, 59, 34 };
		static BYTE kTrans2[] = { 19, 31, 34, 47, 34, 35, 42, 42 };
		static BYTE kTrans3[] = { 43, 35, 50, 42, 51, 35, 62, 42, 63, 31, 66, 46, 67, 31, 78, 34, 67, 35, 78, 42, 67, 43, 78, 46, 35, 43, 42, 51, 43, 43, 49, 51, 50, 43, 59, 51 };
		LoadPreL2Dungeon("Levels\\L2Data\\Bonecha2.DUN", 69, 39);
		LoadL2Dungeon("Levels\\L2Data\\Bonecha1.DUN", 69, 39);
		DRLG_ListTrans(sizeof(kTrans1) / 4, kTrans1);
		DRLG_AreaTrans(sizeof(kTrans2) / 4, kTrans2);
		DRLG_ListTrans(sizeof(kTrans3) / 4, kTrans3);
		pLevelPieces = (BYTE *)gaLevelPieces;   /* AddL2Door's ObjSetMicro */
		AddL2Objs(0, 0, MAXDUNX, MAXDUNY);
		SetObjMapRange(ObjIndex(37, 30), 17, 0, 21, 5, 1);
		SetObjMapRange(ObjIndex(37, 46), 13, 0, 16, 5, 2);
		numtrigs = 0;
		return;
	}
	if (setlvlnum == SL_BUTCHERCHAMBER) {
		CreateButcherChamber();
		return;
	}
	if (setlvlnum == SL_HOUSE) {
		CreateHouse();
		return;
	}
	if (IsHorazons(setlvlnum)) {
		CreateHorazons();
		return;
	}
	if (IsWoods(setlvlnum)) {
		CreateWoods();
		return;
	}
	LoadPreL1Dungeon("Levels\\L1Data\\Vile1.DUN", 35, 36);
	LoadL1Dungeon("Levels\\L1Data\\Vile2.DUN", 35, 36);
	AddL1Objs(0, 0, MAXDUNX, MAXDUNY);
	AddVileObjs();
	if (DarkeningStrangeMapOn())
		AddObject(OBJ_CHEST3, 37, 46);   /* the great chest at the Unholy Altar, the Strange Map's (docs/CUT_QUESTS.md) */
	SetMapTrans("Levels\\L1Data\\Vile1.DUN");
	numtrigs = 0;   /* InitNoTriggers */
}

/* Horazon's portal on level 8 (Belzebub's Arcane Entrance Sector): the marked floor, two megatiles by three, laid on open floor of the
 * made level, 12 squares from every stair where it can be, its tome beside it. gnSanctumX is 0 with no such floor, and in a pack without the Sanctum */
static int gnSanctumX, gnSanctumY;
extern BYTE BTYPESL2[161];   /* drlg_l2.cpp */
static void SanctumFloor()
{
	static const BYTE kFloor[3][2] = { { 94, 99 }, { 93, 98 }, { 92, 97 } };
	gnSanctumX = gnSanctumY = 0;
	if (gpEngine->LevelIdByName("Darkening - Horazon's Sanctum") <= 0)
		return;
	/* Two by three megatiles of plain floor with floor all round, away from the stairs; where there is none (more than half of level 8s: 2026-12-30), nearer
	 * the stairs; then with only the tome's megatile, at the south-west corner, open beside it; then on the floor's variants too */
	FillSolidBlockTbls();
	const auto Floor = [](int i, int j, bool bAny) {
		if (dungeon[i][j] == 3)
			return true;
		if (!bAny || dungeon[i][j] >= 161 || BTYPESL2[dungeon[i][j]] != 3)
			return false;
		for (int c = 0; c < 4; c++)
			if (nSolidTable[dPiece[16 + 2 * i + (c & 1)][16 + 2 * j + (c >> 1)]])
				return false;
		return true;
	};
	static const struct { int nRim, nAway; bool bAny; } kTries[6] = { { 1, 11, false }, { 1, 6, false }, { 0, 11, false }, { 0, 6, false }, { 0, 6, true }, { 0, 4, true } };
	for (int n = 0; n < 6 * 34 * 34; n++) {
		const auto &tTry = kTries[n / (34 * 34)];
		const int m = n % (34 * 34), i = 2 + (m * 7 + 11) % 34, j = 2 + (m * 7 + 11) / 34 % 34;
		bool bOpen = Floor(i - 1, j + 3, tTry.bAny);
		for (int y = -tTry.nRim; y < 3 + tTry.nRim && bOpen; y++)
			for (int x = -tTry.nRim; x < 2 + tTry.nRim && bOpen; x++)
				bOpen = Floor(i + x, j + y, tTry.bAny);
		const int nX = 2 * i + 18, nY = 2 * j + 19;
		for (int t = 0; t < numtrigs && bOpen; t++)
			bOpen = abs(trigs[t]._tx - nX) > tTry.nAway || abs(trigs[t]._ty - nY) > tTry.nAway;
		if (!bOpen)
			continue;
		for (int y = 0; y < 3; y++)
			for (int x = 0; x < 2; x++) {
				const WORD *pTile = (const WORD *)&pMegaTiles[(kFloor[y][x] - 1) * 8];
				const int nMx = 2 * (i + x) + 16, nMy = 2 * (j + y) + 16;
				dungeon[i + x][j + y] = kFloor[y][x];
				dPiece[nMx][nMy] = (int)(pTile[0]) + 1;
				dPiece[nMx + 1][nMy] = (int)(pTile[1]) + 1;
				dPiece[nMx][nMy + 1] = (int)(pTile[2]) + 1;
				dPiece[nMx + 1][nMy + 1] = (int)(pTile[3]) + 1;
			}
		gnSanctumX = nX;
		gnSanctumY = nY;
		char szLog[80];
		sprintf(szLog, "Horazon's portal on level 8: its floor at %d,%d", nX, nY);
		gpEngine->Log(szLog);
		return;
	}
	gpEngine->Log("no open floor on level 8 for Horazon's portal");
}

/* diablo.cpp LoadLvlGFX (the megatiles) and CreateLevel for currlevel, with glSeedTbl and the quests set */
extern "C" void DarkeningCreateLevel(int nLevel)
{
	DunSizeOf(nLevel);
	if (IsSetLevel(nLevel)) {
		CreateSetLevel(nLevel);
		return;
	}
	char szName[64];
	setlevel = FALSE;
	currlevel = nLevel;
	leveltype = InitLevelType(nLevel);
	if (pMegaTiles)
		mem_free_dbg(pMegaTiles);
	pMegaTiles = LoadFileInMem(TilesetFile(nLevel, "TIL", szName, sizeof(szName)), NULL);
	switch (leveltype) {
	case DTYPE_CATHEDRAL:
		CreateL5Dungeon(glSeedTbl[currlevel], ENTRY_MAIN);
		InitL1Triggers();
		break;
	case DTYPE_CATACOMBS:
		CreateL2Dungeon(glSeedTbl[currlevel], ENTRY_MAIN);
		InitL2Triggers();
		if (nLevel == 8)
			SanctumFloor();
		break;
	case DTYPE_CAVES:
		CreateL3Dungeon(glSeedTbl[currlevel], ENTRY_MAIN);
		InitL3Triggers();
		for (int nTry = 1; nTry < 40 && DarkeningCaveChamber() && !ChamberReached(); nTry++) {   /* the chamber has cut the caves in two: another */
			CreateL3Dungeon(glSeedTbl[currlevel] + nTry * 7919, ENTRY_MAIN);
			InitL3Triggers();
		}
		break;
	default:
		CreateL4Dungeon(glSeedTbl[currlevel], ENTRY_MAIN);
		InitL4Triggers();
		if (currlevel == 15)
			FillSolidBlockTbls();   /* for BarrelStore */
		break;
	}
}

#ifdef HELLFIRE
/* "diablo:N": the level as Diablo 1.09 makes it, from the same code built without HELLFIRE (darkening_diablo.dll,
 * beside this library) */
static IblisLevelGenerateFn gpfnDiablo;
static IblisLevelPopulateFn gpfnDiabloPopulate;
static IblisMonsterAiFn gpfnDiabloThink;
static IblisObjectOperateFn gpfnDiabloUseObject;
static IblisQuestEventFn gpfnDiabloDied;
static int RegisterDiablo(const char *szKind, const char *szName, void *pfn)
{
	if (strcmp(szKind, "level.generate") == 0)
		gpfnDiablo = (IblisLevelGenerateFn)pfn;
	else if (strcmp(szKind, "level.populate") == 0)
		gpfnDiabloPopulate = (IblisLevelPopulateFn)pfn;
	else if (strcmp(szKind, "monster.ai") == 0)
		gpfnDiabloThink = (IblisMonsterAiFn)pfn;
	else if (strcmp(szKind, "object.operate") == 0)
		gpfnDiabloUseObject = (IblisObjectOperateFn)pfn;
	else if (strcmp(szKind, "quest.event") == 0 && strcmp(szName, "darkening.packs") == 0)
		gpfnDiabloDied = (IblisQuestEventFn)pfn;

	return 1;
}
static int LoadDiablo()
{
	if (!gpfnDiablo) {
		HMODULE hSelf = NULL;
		char szPath[MAX_PATH];
		GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)&LoadDiablo, &hSelf);
		GetModuleFileNameA(hSelf, szPath, MAX_PATH);
		char *pSlash = strrchr(szPath, '\\');
		strcpy(pSlash ? pSlash + 1 : szPath, "darkening_diablo.dll");
		HMODULE hDiablo = LoadLibraryA(szPath);
		IblisModInitFn pfnInit = hDiablo ? (IblisModInitFn)GetProcAddress(hDiablo, "IblisModInit") : NULL;
		static IblisEngine tEngine;
		tEngine = *gpEngine;
		tEngine.Register = RegisterDiablo;
		if (!pfnInit || pfnInit(&tEngine) != IBLIS_MOD_INTERFACE || !gpfnDiablo) {
			gpEngine->Log("darkening.dungeon: darkening_diablo.dll (Diablo's own levels) is missing beside darkening.dll");
			return 0;
		}
	}
	return 1;
}

static int DiabloDungeon(IblisLevelRequest *pRequest)
{
	return LoadDiablo() ? gpfnDiablo(pRequest) : 0;
}
static int DiabloPopulate(IblisPopulateRequest *pRequest)
{
	return LoadDiablo() && gpfnDiabloPopulate ? gpfnDiabloPopulate(pRequest) : 0;
}
#endif

#include <map>
#include <vector>
#include <cstddef>
/* the engine's level id -> the place's param (both behaviours get it). Function statics: this library's file-scope
 * objects with constructors are not constructed here (Devilution's own globals are all plain data). */
static std::map<int, std::string> &LevelParams()
{
	static std::map<int, std::string> aParams;
	return aParams;
}
#define gaLevelParams LevelParams()

/* a door's square, by Diablo's pieces (objects.cpp AddL1Objs, AddL2Objs, AddL3Objs): its own collision is the door
 * object's in Diablo II (blocking while closed, as its doors do), so the square's SOL doesn't block walking there */
static bool IsDoorPiece(int nLevelType, int nPiece)
{
	switch (nLevelType) {
	case DTYPE_CATHEDRAL: return nPiece == 44 || nPiece == 51 || nPiece == 214 || nPiece == 46 || nPiece == 56;
	case DTYPE_CATACOMBS: return nPiece == 13 || nPiece == 541 || nPiece == 17 || nPiece == 542;
	case DTYPE_CAVES: return nPiece == 531 || nPiece == 534;
	}
	return false;
}

/* level 15's pentagram as DRLG_L4 makes it with Diablo's quest active, from the level just made with it closed: L4PENTA2
 * goes where L4PENTA went (the same squares and draws, other megatiles), each megatile's four pieces as DRLG_L4Pass3
 * lays them. The squares whose pieces change (x, y, pillar, SOL), and the square of piece 370, Diablo's way down
 * (InitL4Triggers, once Lazarus's quest is done). Returns the count. */
static int PentagramSquares(int aSquares[][4], int nMax, int *pnDownX, int *pnDownY)
{
	static const BYTE kClosed[9] = { 98, 100, 103, 99, 102, 105, 101, 104, 106 };   /* L4PENTA's inner 3 x 3 */
	static const BYTE kOpen[9] = { 107, 109, 112, 108, 111, 114, 110, 113, 115 };  /* L4PENTA2's */
	*pnDownX = *pnDownY = -1;
	if (setlevel || currlevel != 15 || !pMegaTiles)
		return 0;
	char szName[64];
	DWORD nSol = 0;
	BYTE *pSol = LoadFileInMem(TilesetFile(15, "SOL", szName, sizeof(szName)), &nSol);
	int n = 0;
	for (int j = 0; j < DMAXY; j++) {
		for (int i = 0; i < DMAXX; i++) {
			int k = 0;
			while (k < 9 && dungeon[i][j] != kClosed[k])
				k++;
			if (k == 9)
				continue;
			const int lv = kOpen[k] - 1;
			for (int q = 0; q < 4; q++) {
				const int nPiece = *((WORD *)&pMegaTiles[lv * 8] + q) + 1;
				const int x = 2 * i + 16 + (q & 1), y = 2 * j + 16 + (q >> 1);
				if (nPiece == 370 && *pnDownX < 0) {
					*pnDownX = x;
					*pnDownY = y;
				}
				if (nPiece == dPiece[x][y] || n >= nMax)
					continue;
				aSquares[n][0] = x;
				aSquares[n][1] = y;
				aSquares[n][2] = nPiece - 1;
				aSquares[n][3] = pSol && (DWORD)nPiece <= nSol ? pSol[nPiece - 1] : 0;
				n++;
			}
		}
	}
	if (pSol)
		mem_free_dbg(pSol);
	return n;
}

/* For darkening.quests (darkening_quests.cpp): dungeon level 15's open pentagram for the game seed nSeed, the level
 * made again here (Diablo's globals are this level's afterwards, not the AI's). Returns the count of squares. */
/* a free square nearest the middle of the Butcher's room (2 * setpc + 19 to 26, DrawButcher), with a free one below it to step to */
static void ButcherSquare(int &nX, int &nY)
{
	const int cx = 2 * setpc_x + 22, cy = 2 * setpc_y + 22;
	nX = cx;
	nY = cy;
	for (int r = 0; r < 4; r++)
		for (int y = cy - r; y <= cy + r; y++)
			for (int x = cx - r; x <= cx + r; x++)
				if (!nSolidTable[dPiece[x][y]] && !dObject[x][y] && !nSolidTable[dPiece[x + 1][y + 1]] && !dObject[x + 1][y + 1]) {
					nX = x;
					nY = y;
					return;
				}
}
int DarkeningOpenPentagram(unsigned int nSeed, int aSquares[][4], int nMax)
{
	gtAi.nLevelId = -1;
	int nDownX, nDownY;
	try {
		gbMaxPlayers = 1;
		SetRndSeed((int)nSeed);
		for (int i = 0; i < NUMLEVELS; i++)
			glSeedTbl[i] = GetRndSeed();
		InitQuests();
		DarkeningCreateLevel(15);
	} catch (const Fatal &) {
		return 0;
	}
	return PentagramSquares(aSquares, nMax, &nDownX, &nDownY);
}

/* Warp (Hellfire's AddWarp) needs each level's stairs and where the level lies: kept per engine level id as each is
 * made (its exits, the first of each kind) and as the player's events name its corner. Function statics, as above. */
struct WarpExit {
	int nExit, nX, nY;
};
static std::map<int, std::vector<WarpExit> > &WarpExits()
{
	static std::map<int, std::vector<WarpExit> > tExits;
	return tExits;
}
static std::map<int, std::pair<int, int> > &LevelOrigins()
{
	static std::map<int, std::pair<int, int> > tOrigins;
	return tOrigins;
}
static std::map<int, int> &WarpLevels()
{
	static std::map<int, int> tLevels;
	return tLevels;
}
extern "C" void DarkeningNoteOrigin(int nLevelId, int nOriginX, int nOriginY)
{
	LevelOrigins()[nLevelId] = std::make_pair(nOriginX, nOriginY);
}
/* whether a point (in sub-tiles) is within nReach sub-tiles of a level's stairs, which take whoever stands beside them */
extern "C" int DarkeningNearStairs(int nLevelId, int nX, int nY, int nReach)
{
	std::map<int, std::vector<WarpExit> >::iterator it = WarpExits().find(nLevelId);
	std::map<int, std::pair<int, int> >::iterator o = LevelOrigins().find(nLevelId);
	if (it == WarpExits().end() || o == LevelOrigins().end())
		return 0;
	for (const WarpExit &e : it->second)
		if (abs(o->second.first + 2 * e.nX + 1 - nX) <= nReach && abs(o->second.second + 2 * e.nY + 1 - nY) <= nReach)
			return 1;
	return 0;
}
/* AddWarp: the stairs nearest the caster (in squares), and the square beside them the spell lands on, by the level's
 * type and the stairs' kind; 0 when the level's stairs or corner aren't known */
extern "C" int DarkeningWarpTarget(int nLevelId, int nX, int nY, int *pnX, int *pnY)
{
	std::map<int, std::vector<WarpExit> >::iterator it = WarpExits().find(nLevelId);
	std::map<int, std::pair<int, int> >::iterator o = LevelOrigins().find(nLevelId);
	if (it == WarpExits().end() || o == LevelOrigins().end() || it->second.empty())
		return 0;
	const int nLevel = WarpLevels()[nLevelId];
	const int sx = (nX - o->second.first) / 2, sy = (nY - o->second.second) / 2;
	int nBest = -1, nBestX = 0, nBestY = 0;
	for (size_t i = 0; i < it->second.size(); i++) {
		const WarpExit &e = it->second[i];
		const bool bUp = e.nExit != 1;   /* WM_DIABPREVLVL, WM_DIABTWARPUP; 1 is WM_DIABNEXTLVL */
		int dx, dy;
		if (IsSetLevel(nLevel)) {
			dx = 1; dy = 1;   /* the portal */
		} else if (nLevel <= 4) {
			dx = bUp ? 1 : 0; dy = bUp ? 2 : 1;
		} else if (nLevel <= 8) {
			dx = bUp ? 1 : 0; dy = 1;
		} else if (nLevel <= 12) {
			dx = bUp ? 0 : 1; dy = bUp ? 1 : 0;
		} else if (nLevel <= 16) {
			dx = 1; dy = 0;
		} else if (nLevel <= 20) {
			dx = bUp ? 0 : 1; dy = bUp ? 1 : 0;
		} else {
			dx = bUp ? 1 : 0; dy = 1;
		}
		const int tx = e.nX + dx, ty = e.nY + dy;
		const int d = (sx - tx) * (sx - tx) + (sy - ty) * (sy - ty);
		if (nBest < 0 || d < nBest) {
			nBest = d;
			nBestX = tx;
			nBestY = ty;
		}
	}
	/* the square's middle sub-tile: the stairs take a player one sub-tile from their own (Iblis-Engine 0134), so the
	 * square's first could be in their reach */
	*pnX = o->second.first + 2 * nBestX + 1;
	*pnY = o->second.second + 2 * nBestY + 1;
	return 1;
}
/* where a level's exits past the stairs are (3: the Sanctum's portal on level 8; 4: the one in the Butcher's room), by 16 times the engine's
 * level id and the exit, as the level was last made */
static std::map<int, std::pair<int, int> > &ButcherExits()
{
	static std::map<int, std::pair<int, int> > tExits;
	return tExits;
}
int DarkeningExitAt(int nLevelId, int nExit, int *pnX, int *pnY)
{
	const auto it = ButcherExits().find(16 * nLevelId + nExit);
	if (it == ButcherExits().end())
		return 0;
	*pnX = it->second.first;
	*pnY = it->second.second;
	return 1;
}
static int DungeonMake(IblisLevelRequest *pRequest);
static int Dungeon(IblisLevelRequest *pRequest)
{
	const int nResult = DungeonMake(pRequest);
	if (nResult) {
		std::vector<WarpExit> &tExits = WarpExits()[pRequest->nLevelId];
		tExits.clear();
		for (int i = 0; i < pRequest->nExits && i < IBLIS_LEVEL_EXITS; i++) {
			WarpExit e = { pRequest->aExits[i].nExit, pRequest->aExits[i].nX, pRequest->aExits[i].nY };
			if (e.nExit <= 2)
				tExits.push_back(e);
			if (e.nExit >= 3)
				ButcherExits()[16 * pRequest->nLevelId + e.nExit] = std::make_pair(e.nX, e.nY);
		}
		WarpLevels()[pRequest->nLevelId] = ParamLevel(pRequest->szParam);
	}
	return nResult;
}
static int DungeonMake(IblisLevelRequest *pRequest)
{
	gtAi.nLevelId = -1;
	const char *szParam = pRequest->szParam;
	gaLevelParams[pRequest->nLevelId] = szParam;
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		return DiabloDungeon(pRequest);
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
#ifdef HELLFIRE
	const int nLast = 24;
#else
	const int nLast = 16;
#endif
	if ((nLevel < 1 || nLevel > nLast) && !IsSetLevel(nLevel)) {
		gpEngine->Log("darkening.dungeon: the place's param is the Diablo I dungeon level, 1 to 24 (\"diablo:\" 1 to 16)");
		return 0;
	}
	char szName[64];
	BYTE *pSol = NULL;
	try {
		/* the game's start, single player */
		gbMaxPlayers = 1;
		SetRndSeed((int)pRequest->nGameSeed);
		for (int i = 0; i < NUMLEVELS; i++)
			glSeedTbl[i] = GetRndSeed();
		InitQuests();
		/* LoadGameLevel and CreateLevel for the level */
		DarkeningCreateLevel(nLevel);
		DWORD nSol = 0;
		pSol = LoadFileInMem(TilesetFile(nLevel, "SOL", szName, sizeof(szName)), &nSol);
		/* the squares: dPiece counts pillars from 1 (0 none) */
		pRequest->nWidth = MAXDUNX;
		pRequest->nHeight = MAXDUNY;
		unsigned int nHash = 2166136261u;
		/* an engine older than 0173 has no pTrans in its request */
		const bool bTrans = pRequest->nSize >= (int)(offsetof(IblisLevelRequest, pTrans) + sizeof(pRequest->pTrans)) && pRequest->pTrans;
		for (int y = 0; y < MAXDUNY; y++) {
			for (int x = 0; x < MAXDUNX; x++) {
				const int nPiece = dPiece[x][y];
				pRequest->pPillars[x + MAXDUNX * y] = nPiece > 0 ? (unsigned short)(nPiece - 1) : 0xFFFF;
				pRequest->pSol[x + MAXDUNX * y] = nPiece > 0 && (DWORD)nPiece <= nSol ? pSol[nPiece - 1] : setlevel && (IsHorazons(setlvlnum) || IsWoods(setlvlnum)) ? 1 : 0;
				if (IsDoorPiece(leveltype, nPiece))
					pRequest->pSol[x + MAXDUNX * y] &= ~1;
				if (bTrans)	/* the square's see-through region (engine 0173) */
					pRequest->pTrans[x + MAXDUNX * y] = (unsigned char)dTransVal[x][y];
				nHash = (nHash ^ (unsigned)nPiece) * 16777619u;
			}
		}
		mem_free_dbg(pSol);
		pSol = NULL;
		/* the megatiles, for the automap (engine 0309; an older engine's request has none) */
		if (pRequest->nSize >= (int)(offsetof(IblisLevelRequest, nMegaHeight) + sizeof(pRequest->nMegaHeight)) && pRequest->pMegatiles) {
			const bool bRiver = setlevel && setlvlnum == SL_RIVER;
			const int nMega = bRiver ? RIVER_MEGA : DMAXX;
			for (int x = 0; x < nMega; x++)
				for (int y = 0; y < nMega; y++)
					pRequest->pMegatiles[x * nMega + y] = bRiver ? gaRiverMega[x][y] : dungeon[x][y];
			pRequest->nMegaWidth = nMega;
			pRequest->nMegaHeight = nMega;
		}
		/* the stairs, the first of each kind */
		pRequest->nExits = 0;
		static const int kExitMessages[3] = { WM_DIABPREVLVL, WM_DIABNEXTLVL, WM_DIABTWARPUP };
		for (int nExit = 0; nExit < 3; nExit++) {
			for (int t = 0; t < numtrigs; t++) {
				if (trigs[t]._tmsg == kExitMessages[nExit] && !InCaveChamber(trigs[t]._tx, trigs[t]._ty)) {   /* the chamber's cave mouth is exit 3 */
					IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
					tExit.nExit = nExit;
					tExit.nX = trigs[t]._tx;
					tExit.nY = trigs[t]._ty;
					break;
				}
			}
		}
		/* the red portals of Lazarus's quest (quests.cpp CheckQuests): on level 15 to the lair, at the quest's square
		 * (2 * _qtx + 16, from DRLG_L4's pentagram); in the lair, back at 35,32 (M_StartKill's AddMissile) */
		if (!setlevel && currlevel == 15 && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 3;
			tExit.nX = 2 * quests[Q_BETRAYER]._qtx + 16;
			tExit.nY = 2 * quests[Q_BETRAYER]._qty + 16;
		}
		/* level 15's way down, the open pentagram's piece 370 (InitL4Triggers): its exit 1, closed until
		 * darkening.quests opens the pentagram when Lazarus is dead */
		if (!setlevel && currlevel == 15 && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			int aSquares[64][4], nDownX, nDownY;
			const int nSquares = PentagramSquares(aSquares, 64, &nDownX, &nDownY);
			if (nDownX >= 0) {
				IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
				tExit.nExit = 1;
				tExit.nX = nDownX;
				tExit.nY = nDownY;
			}
			char szLine[128];
			snprintf(szLine, sizeof(szLine), "  the pentagram: %d squares to open, the way down at %d,%d", nSquares, nDownX, nDownY);
			gpEngine->Log(szLine);
		}
		/* the Chamber of Bone: on level 6, its stairs at the quest's square (DrawSChamber's 2 * x + 22, 2 * y + 23;
		 * ForceQuests, CheckQuests), exit 3, walled until the Mythical Book opens them; in the chamber, the way back at
		 * 70,39 (InitSChambTriggers), exit 0 */
		if (!setlevel && currlevel == quests[Q_SCHAMB]._qlevel && QuestStatus(Q_SCHAMB) && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 3;
			tExit.nX = quests[Q_SCHAMB]._qtx;
			tExit.nY = quests[Q_SCHAMB]._qty;
		}
		/* the Poisoned Water Supply: on level 2, the stairs of DRLG_L5's PWATERIN miniset (its _qtx, _qty), exit 3; in it,
		 * the way back at 30,83 (InitPWaterTriggers), exit 0 */
		if (!setlevel && currlevel == quests[Q_PWATER]._qlevel && QuestStatus(Q_PWATER) && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 3;
			tExit.nX = quests[Q_PWATER]._qtx;
			tExit.nY = quests[Q_PWATER]._qty;
		}
		/* King Leoric's Tomb: on level 3, the stairs of the SKngDO piece (DrawSkelKing's 2 * x + 28, 2 * y + 23), exit 3;
		 * in it, the way back at 82,42 (InitSKingTriggers), exit 0 */
		if (!setlevel && currlevel == quests[Q_SKELKING]._qlevel && QuestStatus(Q_SKELKING) && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 3;
			tExit.nX = quests[Q_SKELKING]._qtx;
			tExit.nY = quests[Q_SKELKING]._qty;
		}
		if (setlevel && setlvlnum == SL_SKELKING && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 0;
			tExit.nX = 82;
			tExit.nY = 42;
		}
		if (setlevel && setlvlnum == SL_POISONWATER && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 0;
			tExit.nX = 30;
			tExit.nY = 83;
		}
		if (setlevel && setlvlnum == SL_WORMLAIR && pRequest->nExits < IBLIS_LEVEL_EXITS) {   /* its stairs up, as InitL3Triggers finds a level's */
			for (int j = 0, bFound = 0; j < MAXDUNY && !bFound; j++)
				for (int i = 0; i < MAXDUNX && !bFound; i++)
					if (dPiece[i][j] == 171) {
						IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
						tExit.nExit = 0;
						tExit.nX = i;
						tExit.nY = j;
						bFound = 1;
					}
		}
		if (setlevel && setlvlnum == SL_BONECHAMB && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 0;
			tExit.nX = 70;
			tExit.nY = 39;
		}
		/* the Butcher's Old Chamber: on level 2, a red portal in the middle of the Butcher's room (DrawButcher's square), exit 4,
		 * closed until a town portal is cast there (only in a pack with the chamber: an exit its manifest doesn't name stops the
		 * game); in it, the one back, on the marked floor, exit 0 */
		if (!setlevel && currlevel == quests[Q_BUTCHER]._qlevel && QuestStatus(Q_BUTCHER) && pRequest->nExits < IBLIS_LEVEL_EXITS
		    && gpEngine->LevelIdByName("Darkening - The Butcher's Chamber") > 0) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 4;
			ButcherSquare(tExit.nX, tExit.nY);
		}
		/* Horazon's Sanctum: on level 8 a portal on the marked floor, exit 3, closed until the tome beside it is read; in the Sanctum the one
		 * back (0) and, by the lever, the one to the Pit (1); in the Pit back (0) and on to the hall (1); in the hall back (0) */
		if (!setlevel && currlevel == 8 && gnSanctumX > 0 && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 3;
			tExit.nX = gnSanctumX;
			tExit.nY = gnSanctumY;
		}
		if (setlevel && IsHorazons(setlvlnum) && pRequest->nExits + 1 < IBLIS_LEVEL_EXITS) {
			static const int kAt[3][2][2] = { { { 54, 84 }, { 78, 31 } }, { { 22, 48 }, { 69, 49 } }, { { 42, 82 }, { 0, 0 } } };
			for (int i = 0; i < 2 && kAt[setlvlnum - SL_SANCTUM][i][0]; i++) {
				IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
				tExit.nExit = i;
				tExit.nX = kAt[setlvlnum - SL_SANCTUM][i][0];
				tExit.nY = kAt[setlvlnum - SL_SANCTUM][i][1];
			}
		}
		/* the Island of the Sunless Sea: on level 12 the chamber's cave mouth, exit 3, shut until the three right stones are touched */
		if (!setlevel && currlevel == 12 && DarkeningCaveChamber() && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 3;
			tExit.nX = 16 + 2 * gnCaveChamberX + 16;
			tExit.nY = 16 + 2 * gnCaveChamberY + 5;
			char szAt[80];
			snprintf(szAt, sizeof(szAt), "the chamber of the four stones at %d,%d", 16 + 2 * gnCaveChamberX, 16 + 2 * gnCaveChamberY);
			gpEngine->Log(szAt);
		}
		/* Shadowfang: on level 14, in the court of the room of the lever, a red portal to the River of Flame, exit 3, shut until the lever is pulled */
		if (!setlevel && currlevel == 14 && gpEngine->LevelIdByName("Darkening - The River of Flame") > 0 && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 3;
			tExit.nX = 16 + 2 * gnForgeRoomX + 9;
			tExit.nY = 16 + 2 * gnForgeRoomY + 5;
			char szAt[80];
			snprintf(szAt, sizeof(szAt), "the room of the lever at %d,%d", 16 + 2 * gnForgeRoomX, 16 + 2 * gnForgeRoomY);
			gpEngine->Log(szAt);
		}
		/* The Fallen Angel: on level 15 a red portal in the middle of the store of barrels, exit 4, shut until all are broken */
		int nStoreX, nStoreY;
		if (pRequest->nExits < IBLIS_LEVEL_EXITS && BarrelStore(&nStoreX, &nStoreY)) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 4;
			tExit.nX = nStoreX;
			tExit.nY = nStoreY;
			char szAt[80];
			snprintf(szAt, sizeof(szAt), "the store of barrels at %d,%d", nStoreX, nStoreY);
			gpEngine->Log(szAt);
		}
		/* Lights in the Wood: in the passage the cave mouth back to town (0) and the one to the woods (1); in the woods the way back (0) */
		if (setlevel && IsWoods(setlvlnum) && pRequest->nExits + 1 < IBLIS_LEVEL_EXITS) {
			static const int kAt[6][3] = { { 0, 24, 87 }, { 1, 20, 23 }, { 0, 79, 27 }, { 0, 93, 90 }, { 0, 19, 130 }, { 0, 32, 81 } };
			for (int i = setlvlnum == SL_PASSAGE ? 0 : setlvlnum - SL_WOODS + 2; i < (setlvlnum == SL_PASSAGE ? 2 : setlvlnum - SL_WOODS + 3); i++) {
				IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
				tExit.nExit = kAt[i][0];
				tExit.nX = kAt[i][1];
				tExit.nY = kAt[i][2];
			}
		}
		if (setlevel && setlvlnum == SL_HOUSE && pRequest->nExits < IBLIS_LEVEL_EXITS) {   /* before the door in its far wall */
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 0;
			tExit.nX = 23;
			tExit.nY = 17;
		}
		if (setlevel && setlvlnum == SL_BUTCHERCHAMBER && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 0;
			tExit.nX = 48;
			tExit.nY = 64;
		}
		if (setlevel && setlvlnum == SL_VILEBETRAYER && pRequest->nExits < IBLIS_LEVEL_EXITS) {
			IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
			tExit.nExit = 0;
			tExit.nX = 35;
			tExit.nY = 32;
		}
		char szLine[256];
		snprintf(szLine, sizeof(szLine), "dungeon level %d for game seed %u (its seed %u): dPiece hash %08X, %d stairs, quests here:%s%s%s%s%s%s%s",
		    nLevel, pRequest->nGameSeed, (unsigned)glSeedTbl[currlevel], nHash, pRequest->nExits,
		    QuestStatus(Q_BUTCHER) ? " Butcher" : "", QuestStatus(Q_SKELKING) ? " SkeletonKing" : "", QuestStatus(Q_LTBANNER) ? " Banner" : "",
		    QuestStatus(Q_BLIND) ? " Blind" : "", QuestStatus(Q_BLOOD) ? " Blood" : "", QuestStatus(Q_SCHAMB) ? " Bone" : "",
		    QuestStatus(Q_WARLORD) ? " Warlord" : "");
		gpEngine->Log(szLine);
		return 1;
	} catch (const Fatal &tFatal) {
		if (pSol)
			mem_free_dbg(pSol);
		char szLine[320];
		snprintf(szLine, sizeof(szLine), "darkening.dungeon, level %d: %s", nLevel, tFatal.szText);
		gpEngine->Log(szLine);
		return 0;
	}
}

/* ---- the monsters: darkening.monsters (level.populate) ----
 *
 * Where Diablo puts a level's monsters when a player first comes in, in Devilution's order (diablo.cpp
 * LoadGameLevel): InitLevelMonsters, the level made again (CreateLevel, as above), FillSolidBlockTbls, then from the
 * level's seed GetLevelMTypes and InitThemes, then from it again one seed drawn (glMid1Seed) and InitMonsters. Each
 * monster goes to the engine as the Darkening's monstats row of its type (rows in Diablo's monster order, from
 * data/darkening/monster_rows.txt), a unique one as its own row when the Darkening has one. */
static const char *MonsterRow(int nType, const char *szName)
{
	static std::string *aNames, *aIds;
	static int nRows;
	if (!aNames) {
		/* data/darkening/monster_rows.txt (tools/monster_pack.py): each Darkening row's name, in Diablo's monster
		 * order, and its monstats Id */
		unsigned int nSize = 0;
		const char *pText = (const char *)gpEngine->ReadFile("data\\darkening\\monster_rows.txt", &nSize);
		aNames = new std::string[1024];
		aIds = new std::string[1024];
		for (unsigned int i = 0, nLine = 0; pText && i < nSize && nRows < 1024; ++nLine) {
			unsigned int j = i;
			while (j < nSize && pText[j] != '\n')
				++j;
			std::string sLine(pText + i, j - i);
			if (!sLine.empty() && sLine.back() == '\r')
				sLine.pop_back();
			const size_t nTab = sLine.find('\t');
			if (nLine > 0 && nTab != std::string::npos) {
				aNames[nRows] = sLine.substr(0, nTab);
				aIds[nRows++] = sLine.substr(nTab + 1);
			}
			i = j + 1;
		}
	}
	const auto Base = [](const std::string &sId) {   // "Fallen One (2)" is a second "Fallen One"
		const size_t n = sId.rfind(" (");
		return n != std::string::npos && sId.back() == ')' ? sId.substr(0, n) : sId;
	};
	if (nType >= 0 && nType < nRows && Base(aNames[nType]) == szName)
		return aIds[nType].c_str();
	/* a unique (nType -1) takes the last row of its name: the uniques' rows follow the monster types', so "The
	 * Butcher" the unique (level 6, as Diablo's PlaceUniqueMonst makes him) is "The Butcher (2)", not his type's row */
	if (nType < 0) {
		for (int i = nRows - 1; i >= 0; i--)
			if (Base(aNames[i]) == szName)
				return aIds[i].c_str();
		return NULL;
	}
	for (int i = 0; i < nRows; i++)
		if (Base(aNames[i]) == szName)
			return aIds[i].c_str();
	return NULL;
}

/* Diablo's uniques that talk first (UniqMonst's mtalkmsg) whose talk the Darkening has so far (darkening_quests.cpp's
 * MonsterTalk): placed as their "<Id> (talking)" row, an NPC a click talks to, until the talk turns them on the player */
static bool IsTalker(int nUnique)
{
	return nUnique == UMT_GARBUD || nUnique == UMT_ZHAR || nUnique == UMT_WARLORD || nUnique == UMT_LACHDAN || nUnique == UMT_SNOTSPIL;
}
static const char *TalkerRow(const char *szRow)
{
	static std::map<std::string, std::string> *pRows;
	if (!pRows)
		pRows = new std::map<std::string, std::string>;
	std::string &s = (*pRows)[szRow];
	if (s.empty())
		s = std::string(szRow) + " (talking)";
	return s.c_str();
}

static const char *const kObjectRow[] = {   /* Diablo's _object_id (enums.h) -> its objects.txt row, NULL for none */
	"object:darkening:l1light", "object:darkening:l1ldoor", "object:darkening:l1rdoor", "object:darkening:skfire",
	"object:darkening:lever", "object:darkening:chest1", "object:darkening:chest2", "object:darkening:chest3",
	NULL, "object:darkening:candle2", NULL, "object:darkening:bannerl",
	"object:darkening:bannerm", "object:darkening:bannerr", "object:darkening:skpile", NULL,
	NULL, NULL, NULL, NULL,
	"object:darkening:crux1", "object:darkening:crux2", "object:darkening:crux3", "object:darkening:stand",
	"object:darkening:angel", "object:darkening:book2l", "object:darkening:bcross", "object:darkening:nudew2r",
	"object:darkening:switchskl", "object:darkening:tnudem1", "object:darkening:tnudem2", "object:darkening:tnudem3",
	"object:darkening:tnudem4", "object:darkening:tnudew1", "object:darkening:tnudew2", "object:darkening:tnudew3",
	"object:darkening:torture1", "object:darkening:torture2", "object:darkening:torture3", "object:darkening:torture4",
	"object:darkening:torture5", "object:darkening:book2r", "object:darkening:l2ldoor", "object:darkening:l2rdoor",
	"object:darkening:torchl", "object:darkening:torchr", "object:darkening:torchl2", "object:darkening:torchr2",
	"object:darkening:sarc", "object:darkening:flamehole", "object:darkening:flamelvr", "object:darkening:water",
	"object:darkening:booklvr", "object:darkening:trapl", "object:darkening:trapr", "object:darkening:bookshelf",
	"object:darkening:weaprack", "object:darkening:barrel", "object:darkening:barrelex", "object:darkening:shrinel",
	"object:darkening:shriner", "object:darkening:skelbook", "object:darkening:bookcasel", "object:darkening:bookcaser",
	"object:darkening:bookstand", "object:darkening:bookcandle", "object:darkening:bloodftn", "object:darkening:decap",
	"object:darkening:tchest1", "object:darkening:tchest2", "object:darkening:tchest3", "object:darkening:blindbook",
	"object:darkening:bloodbook", "object:darkening:pedistal", "object:darkening:l3ldoor", "object:darkening:l3rdoor",
	"object:darkening:purifyingftn", "object:darkening:armorstand", "object:darkening:armorstandn", "object:darkening:goatshrine",
	"object:darkening:cauldron", "object:darkening:murkyftn", "object:darkening:tearftn", "object:darkening:altboy",
	"object:darkening:mcircle1", "object:darkening:mcircle2", "object:darkening:storybook", "object:darkening:storycandle",
	"object:darkening:steeltome", "object:darkening:wararmor", "object:darkening:warweap", "object:darkening:tbcross",
	"object:darkening:weaponrack", "object:darkening:weaponrackn", "object:darkening:mushpatch", "object:darkening:lazstand",
	"object:darkening:slainhero", "object:darkening:signchest", NULL,
};

/* Hellfire's Crypt and Hive draw some objects with their own art (objects.cpp InitObjectGFX's ObjCryptLoadList and
 * ObjHiveLoadList): their rows are "<row>_crypt" and "<row>_hive" (tools/object_pack.py), used on dungeon levels 21 to
 * 24 and 17 to 20 */
static bool HasCryptArt(int ot)
{
	return ot == OBJ_L1LDOOR || ot == OBJ_L1RDOOR || ot == OBJ_LEVER || ot == OBJ_CANDLE2 || ot == OBJ_SARC || ot == OBJ_FLAMELVR
	    || ot == OBJ_BARREL || ot == OBJ_BARRELEX || ot == OBJ_BOOKCANDLE || ot == OBJ_STORYBOOK || ot == OBJ_STORYCANDLE;
}
static bool HasHiveArt(int ot)
{
	return ot == OBJ_BARREL || ot == OBJ_BARRELEX;
}
static const char *ObjectRowAt(int ot, int nDlvl)
{
	const char *szRow = ot >= 0 && ot < (int)(sizeof(kObjectRow) / sizeof(kObjectRow[0])) ? kObjectRow[ot] : NULL;
	if (!szRow)
		return NULL;
	const char *szSuffix = nDlvl >= 21 && nDlvl <= 24 && HasCryptArt(ot) ? "_crypt" : nDlvl >= 17 && nDlvl <= 20 && HasHiveArt(ot) ? "_hive" : NULL;
	if (!szSuffix)
		return szRow;
	static std::map<std::string, std::string> &aNames = *new std::map<std::string, std::string>();   /* kept: spawn plans point at them */
	std::string &sName = aNames[std::string(szRow) + szSuffix];
	if (sName.empty())
		sName = std::string(szRow) + szSuffix;
	return sName.c_str();
}
/* an objects.txt row Name as a kind's row, its _crypt or _hive one too */
static bool IsRowOf(const char *szRowName, const char *szObject)
{
	const size_t n = strlen(szRowName);
	return _strnicmp(szRowName, szObject, n) == 0 && (!szObject[n] || !_stricmp(szObject + n, "_crypt") || !_stricmp(szObject + n, "_hive"));
}

static const char *ItemCode(int nIndex);
static int ItemLevel(int nDlvl);

/* the items Diablo leaves on a level's floor (items.cpp AddInitItems): Diablo's index and the square */
struct FloorItem {
	int nIndex, nX, nY;
};
static std::vector<FloorItem> &FloorItems()
{
	static std::vector<FloorItem> aItems;
	return aItems;
}

/* items.cpp's ItemPlace */
static BOOL FloorItemPlace(int xp, int yp)
{
	return dMonster[xp][yp] == 0 && dPlayer[xp][yp] == 0 && dItem[xp][yp] == 0 && dObject[xp][yp] == 0
	    && !(dFlags[xp][yp] & BFLAG_POPULATED) && !nSolidTable[dPiece[xp][yp]];
}

/* items.cpp's InitItems for a level that isn't a set level: its random numbers in Diablo's order (one drawn and not
 * used, the quest items, then AddInitItems' three to five healing or mana potions, each from its own seed), so the
 * theme rooms that follow draw what Diablo's do. The Magic Rock lies on its stand (SpawnRock: GetItemAttrs's draw for
 * its armour, none), the Anvil of Fury on its set piece; the crypt's notes (Hellfire, 21 to 23) on the crypt. */
static void DarkeningInitItems()
{
	FloorItems().clear();
	memset(dItem, 0, sizeof(dItem));
	GetRndSeed();   // InitItems' "s", unused
	if (QuestStatus(Q_ROCK)) {   /* SpawnRock: on the level's stand, if it has one */
		for (int i = 0; i < nobjects; i++) {
			const ObjectStruct &o = object[objectactive[i]];
			if (o._otype != OBJ_STAND)
				continue;
			dItem[o._ox][o._oy] = (char)(FloorItems().size() + 1);
			random_(20, 1);   /* GetItemAttrs: iMinAC + random(iMaxAC - iMinAC + 1) */
			FloorItems().push_back({ IDI_ROCK, o._ox, o._oy });
			break;
		}
	}
	if (QuestStatus(Q_ANVIL)) {   /* SpawnQuestItem(IDI_ANVIL, 2 * setpc_x + 27, 2 * setpc_y + 27, 0, 1) */
		const int x = 2 * setpc_x + 27, y = 2 * setpc_y + 27;
		dItem[x][y] = (char)(FloorItems().size() + 1);
		random_(20, 1);   /* GetItemAttrs */
		FloorItems().push_back({ IDI_ANVIL, x, y });
	}
	if (currlevel > 0 && currlevel < 16) {
		const int rnd = random_(11, 3) + 3;
		for (int j = 0; j < rnd; j++) {
			int x = random_(12, 80) + 16;
			int y = random_(12, 80) + 16;
			while (!FloorItemPlace(x, y)) {
				x = random_(12, 80) + 16;
				y = random_(12, 80) + 16;
			}
			dItem[x][y] = j + 1;
			SetRndSeed(GetRndSeed());   // the item's seed
			FloorItems().push_back({ random_(12, 2) != 0 ? IDI_HEAL : IDI_MANA, x, y });
		}
	}
#ifdef HELLFIRE
	if (currlevel >= 21 && currlevel <= 23) {   /* SpawnNote: a torn note of Na-Krul's on each of the Crypt's first three */
		int x = random_(12, 80) + 16;
		int y = random_(12, 80) + 16;
		while (!FloorItemPlace(x, y)) {
			x = random_(12, 80) + 16;
			y = random_(12, 80) + 16;
		}
		const int id = currlevel == 22 ? IDI_NOTE2 : currlevel == 23 ? IDI_NOTE3 : IDI_NOTE1;
		dItem[x][y] = (char)(FloorItems().size() + 1);
		random_(20, 1);   /* GetItemAttrs */
		FloorItems().push_back({ id, x, y });
	}
#endif
}

/* a level's monsters and objects as Diablo's LoadGameLevel makes them, single player (throws Fatal) */
/* Diablo's cut monsters back in its lists (owner, 2026-12-01 and 2026-12-22; rules/levels.json "restored"): Diablo never
 * places these (MonstAvailTbl's MAT_NEVER), though they have their art, sounds, numbers and AI. On Hellfire's table's levels
 * (the owner's choice over Diablo's earlier ones), in both libraries. Only with the pack of the Diablo II classes: 1.0's
 * dungeons are Diablo's own. Its "Bone Demon" is Hellfire's Crypt's, which is there already. */
static void RestoreCutMonsters()
{
	static bool bDone;
	if (bDone || !Strength().bOn)
		return;
	bDone = true;
	static const struct { const char *szName; int nMin, nMax; } kCut[15] = {
		{ "Invisible Lord", 36, 39 }, { "Wyrm", 9, 13 }, { "Cave Slug", 11, 15 }, { "Devil Wyrm", 13, 17 }, { "Devourer", 15, 19 },
		{ "Red Death", 14, 18 }, { "Litch Demon", 16, 20 }, { "Undead Balrog", 20, 24 }, { "Incinerator", 40, 43 },
		{ "Flame Lord", 42, 45 }, { "Doom Fire", 44, 47 }, { "Hell Burner", 46, 47 }, { "Hollow One", 34, 37 },
		{ "Pain Master", 36, 39 }, { "Reality Weaver", 38, 39 },
	};
	for (int i = 0; i < NUM_MTYPES; i++)
		for (const auto &t : kCut)
			if (strcmp(monsterdata[i].mName, t.szName) == 0) {
				monsterdata[i].mMinDLvl = t.nMin;
				monsterdata[i].mMaxDLvl = t.nMax;
				MonstAvailTbl[i] = 3;   // MAT_ALWAYS | MAT_RETAIL (monstdat.cpp)
			}
}

/* pLevelPieces: the micros Diablo's ObjSetMicro copies for drawing, not used here (16 words a piece, Hell's size).
 * InitObjects calls ObjSetMicro too (AddL2Door and AddL3Door, for the Catacombs' and Caves' doors), so MakeLevel needs
 * it as much as a door's use does: without it, Catacombs 1, Caves 1 and Hell 1 crashed as they were made, reading
 * through a null pLevelPieces (2026-12-08). */
/* Ogden's bounty (errands.h): the unique monsters a game has on their level whatever its draw of monsters, as Diablo makes sure of
 * its quests' (GetLevelMTypes): set as the game begins, by its seed and difficulty, and the same for every copy of the level made */
static std::map<unsigned long long, std::set<int>> &Bounties()
{
	static std::map<unsigned long long, std::set<int>> tBounties;
	return tBounties;
}
static std::vector<int> gaBountyNow;   /* the types of the level being made */
int DarkeningBountyType(int i)
{
	return i >= 0 && i < (int)gaBountyNow.size() ? gaBountyNow[i] : -1;
}
static void MakeLevel(int nLevel, unsigned int nGameSeed, int nDifficulty, int *pnAfterMonsters, int *pnBeforeThemes)
{
	RestoreCutMonsters();
	gtAi.nLevelId = -1;   // Diablo's globals are this level's now
	gbMaxPlayers = 1;
	gnDifficulty = nDifficulty;
	gaBountyNow.clear();
	if (nLevel == SET_LEVEL + SL_HOUSE) {
		const auto itHouse = Houses().find(((unsigned long long)(unsigned)nDifficulty << 32) | nGameSeed);
		gnHouseDemon = itHouse == Houses().end() ? -1 : itHouse->second;
	}
	if (nLevel >= 1 && nLevel <= 16 && !Bounties().empty())
		for (const int u : Bounties()[((unsigned long long)(unsigned)nDifficulty << 32) | nGameSeed])
			if (UniqMonst[u].mlevel == nLevel)
				gaBountyNow.push_back(UniqMonst[u].mtype);
	SetRndSeed((int)nGameSeed);
	for (int i = 0; i < NUMLEVELS; i++)
		glSeedTbl[i] = GetRndSeed();
	InitQuests();
	if (IsSetLevel(nLevel)) {   /* LoadGameLevel's set level: LoadSetMap, GetLevelMTypes, InitMonsters, InitItems */
		SetRndSeed(glSeedTbl[DungeonLevel(nLevel)]);
		DarkeningCreateLevel(nLevel);
		GetLevelMTypes();
		FillSolidBlockTbls();
		FreeObjectGFX();   /* InitObjectGFX adds to Diablo's 40 object files each time: a level made again overran them */
		InitObjectGFX();
		InitMonsters();
		*pnAfterMonsters = nummonsters;
		pLevelPieces = (BYTE *)gaLevelPieces;
		DarkeningInitItems();
		*pnBeforeThemes = nummonsters;
		return;
	}
	currlevel = nLevel;
	leveltype = InitLevelType(nLevel);
	InitLevelMonsters();
	DarkeningCreateLevel(nLevel);
	FillSolidBlockTbls();
	SetRndSeed(glSeedTbl[currlevel]);
	GetLevelMTypes();
	InitThemes();
	FreeObjectGFX();   /* as FreeGameMem does between levels: InitObjectGFX adds to Diablo's 40 object files */
	InitObjectGFX();   /* LoadAllGFX's part the objects need: their file list (the graphics stand empty) */
	SetRndSeed(glSeedTbl[currlevel]);
	GetRndSeed();   // glMid1Seed
	InitMonsters();
	*pnAfterMonsters = nummonsters;
	GetRndSeed();   // glMid2Seed
	pLevelPieces = (BYTE *)gaLevelPieces;
	InitObjects();
	DarkeningInitItems();
	*pnBeforeThemes = nummonsters;
	if (currlevel < 17)
		CreateThemeRooms();
}

/* ---- the trapped objects, for the Rogue's sight of traps (object.label, Iblis-Engine 0355) ----
 * The squares of a level of a game whose Diablo object has its _oTrapFlag: set as the level's objects are placed, and
 * kept as they fire (SetOffTraps) and are disarmed (DarkeningTryDisarm). The label asks it on the client, so it is
 * read under its own lock and never makes a level. */
static std::mutex &TrappedLock()
{
	static std::mutex tLock;
	return tLock;
}
static std::map<unsigned long long, std::set<int>> &TrappedSquares()
{
	static std::map<unsigned long long, std::set<int>> aSquares;
	return aSquares;
}
static void NoteTrap(int nLevelId, unsigned int nGameSeed, int nX, int nY, bool bTrapped)
{
	std::lock_guard<std::mutex> tGuard(TrappedLock());
	std::set<int> &aSet = TrappedSquares()[((unsigned long long)(unsigned)nLevelId << 32) | nGameSeed];
	if (bTrapped)
		aSet.insert((nX << 16) | (nY & 0xFFFF));
	else
		aSet.erase((nX << 16) | (nY & 0xFFFF));
}
/* whether the Diablo object at a square of a level of a game is trapped; a "diablo:" level's are
 * darkening_diablo.dll's, asked when that library is loaded */
extern "C" __declspec(dllexport) int DarkeningTrappedAt(int nLevelId, unsigned int nGameSeed, int nX, int nY)
{
	{
		std::lock_guard<std::mutex> tGuard(TrappedLock());
		const auto it = TrappedSquares().find(((unsigned long long)(unsigned)nLevelId << 32) | nGameSeed);
		if (it != TrappedSquares().end())
			return it->second.count((nX << 16) | (nY & 0xFFFF)) ? 1 : 0;
	}
#ifdef HELLFIRE
	typedef int (*TrappedFn)(int, unsigned int, int, int);
	HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
	TrappedFn pfn = hDiablo ? (TrappedFn)GetProcAddress(hDiablo, "DarkeningTrappedAt") : NULL;
	return pfn ? pfn(nLevelId, nGameSeed, nX, nY) : 0;
#else
	return 0;
#endif
}
/* GetObjectStr: for the Rogue, a trapped object is "Trapped <its name>" in red (COL_RED; Diablo II's colour 1) */
static int ObjectLabel(const IblisObjectLabel *pLabel)
{
	/* Horazon's books: Diablo's Books of Blood by another name */
	const auto itSet = gaLevelParams.find(pLabel->nLevelId);
	if (pLabel->szObject && strstr(pLabel->szObject, "bloodbook") && itSet != gaLevelParams.end()) {
		const int nLevel = ParamLevel(itSet->second.c_str() + (itSet->second.compare(0, 7, "diablo:") ? 0 : 7));
		if (nLevel == 8 || IsHorazons(nLevel - SET_LEVEL)) {
			const int nY = (pLabel->nY - pLabel->nOriginY) >> 1, nX = (pLabel->nX - pLabel->nOriginX) >> 1;
			snprintf(pLabel->szOut, pLabel->nOut, "%s", nLevel == 8 ? "Arcane Tome" : nLevel == SET_LEVEL + SL_SANCTUMHALL ? "Book of Names"
			    : nY > 70 ? "Tome of Warning" : nX < 30 ? "Tome of Knowledge" : nX > 60 ? "The Creature of Flame" : "Horazon's Journal");
			return 1;
		}
	}
	if (pLabel->szObject && strstr(pLabel->szObject, "book2l") && itSet != gaLevelParams.end() && ParamLevel(itSet->second.c_str()) == SET_LEVEL + SL_VILEBETRAYER) {
		snprintf(pLabel->szOut, pLabel->nOut, "Book of Vileness");   /* GetObjectStr's, in the lair */
		return 1;
	}
	if (pLabel->nSize < (int)(offsetof(IblisObjectLabel, pnColor) + sizeof(int *)) || !pLabel->szPlayerClass
	    || strcmp(pLabel->szPlayerClass, "drg") != 0)   /* the Rogue's playerclass.txt code */
		return 0;
	const int nX = (pLabel->nX - pLabel->nOriginX) >> 1, nY = (pLabel->nY - pLabel->nOriginY) >> 1;
	if (!DarkeningTrappedAt(pLabel->nLevelId, pLabel->nGameSeed, nX, nY))
		return 0;
	snprintf(pLabel->szOut, pLabel->nOut, "Trapped %s", pLabel->szName);
	*pLabel->pnColor = 1;
	return 1;
}

/* the haven in Horazon's great hall, the room in its corner: its door, and whether it is open in a game (nSet 1: it opens, 0: it is shut
 * again, a new game; -1 asks) */
bool DarkeningHavenDoor(int nX, int nY)
{
	return nX >= 64 && nY >= 56;
}
bool DarkeningHavenOpen(unsigned int nSeed, int nSet)
{
	static std::set<unsigned int> tOpen;
	if (nSet == 1)
		tOpen.insert(nSeed);
	else if (nSet == 0)
		tOpen.erase(nSeed);
	return tOpen.count(nSeed) != 0;
}

static int PlaceMonsters(IblisPopulateRequest *pRequest)
{
	gtAi.nLevelId = -1;
	const char *szParam = pRequest->szParam;
	gaLevelParams[pRequest->nLevelId] = szParam;
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		return DiabloPopulate(pRequest);
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	if ((nLevel < 1 || nLevel > 24) && !IsSetLevel(nLevel))
		return 0;
	try {
		int nAfterMonsters, nBeforeThemes;
		MakeLevel(nLevel, pRequest->nGameSeed, pRequest->nDifficulty, &nAfterMonsters, &nBeforeThemes);
		{
			char szThemes[120];
			snprintf(szThemes, sizeof(szThemes), "  monster slots: %d after InitMonsters, %d after InitObjects, %d after %d theme rooms",
			    nAfterMonsters, nBeforeThemes, nummonsters, numthemes);
			gpEngine->Log(szThemes);
		}
		int nMissing = 0;
		pRequest->nSpawns = 0;
		for (int a = 0; a < nummonsters && pRequest->nSpawns < IBLIS_POPULATE_MAX; a++) {
			const int m = monstactive[a];
			const MonsterStruct &tMonster = monster[m];
			if (m < MAX_PLRS || (tMonster._mx == 1 && tMonster._my == 0))   // the players' golems' places, off the map
				continue;
			if (tMonster._mx == 0 && tMonster._my == 0)   // a skeleton waiting in a sarcophagus (PreSpawnSkeleton): out when it opens
				continue;
			const char *szRow = NULL;
			if (tMonster._uniqtype)
				szRow = MonsterRow(-1, UniqMonst[tMonster._uniqtype - 1].mName);
			if (!szRow)
				szRow = MonsterRow(tMonster.MType->mtype, tMonster.MData->mName);
			if (nLevel == SET_LEVEL + SL_BUTCHERCHAMBER && tMonster.MType->mtype == MT_CLEAVER)
				szRow = "The Butcher (3)";   /* tools/old_butcher.py */
			if (nLevel == SET_LEVEL + SL_PIT && tMonster._uniqtype)
				szRow = "Blacktongue (2)";   /* tools/old_butcher.py's too */
			if (nLevel == SET_LEVEL + SL_WOODS && tMonster._uniqtype)
				szRow = "darkening:Andariel";
			if (!szRow) {
				nMissing++;
				continue;
			}
			if (tMonster._uniqtype && tMonster.mtalkmsg && tMonster._mgoal == MGOAL_INQUIRING && IsTalker(tMonster._uniqtype - 1))
			{
				szRow = TalkerRow(szRow);   /* waiting to talk: its NPC row (tools/monster_pack.py TALKERS) */
				char szTalker[160];
				snprintf(szTalker, sizeof(szTalker), "  %s waits to talk at %d,%d", szRow, tMonster._mx, tMonster._my);
				gpEngine->Log(szTalker);
			}
			IblisSpawn &tSpawn = pRequest->pSpawns[pRequest->nSpawns++];
			tSpawn.szMonster = szRow;
			tSpawn.nX = tMonster._mx;
			tSpawn.nY = tMonster._my;
		}
		/* Fleshdoom (the cut quest Shadowfang's) on dungeon level 13, alone, on open ground well away from the stairs: drawn from numbers of its own, so that
		 * the rest of the level is what it was */
		if (nLevel == SET_LEVEL + SL_TEMPLE && pRequest->nSpawns < IBLIS_POPULATE_MAX) {   /* Izual, on the pentagram */
			IblisSpawn &tSpawn = pRequest->pSpawns[pRequest->nSpawns++];
			tSpawn.szMonster = "darkening:Izual";
			tSpawn.nX = 61;
			tSpawn.nY = 47;
		}
		if (nLevel == 13 && gpEngine->LevelIdByName("Darkening - The River of Flame") > 0) {
			unsigned int nRoll = pRequest->nGameSeed ^ 0x5F1E5D00u;
			for (int nTry = 0; nTry < 4000 && pRequest->nSpawns < IBLIS_POPULATE_MAX; nTry++) {
				nRoll = nRoll * 1103515245u + 12345u;
				const int x = 17 + (nRoll >> 8) % 78, y = 17 + (nRoll >> 17) % 78;
				bool bOpen = true;
				for (int t = 0; t < numtrigs && bOpen; t++)
					bOpen = abs(trigs[t]._tx - x) > 18 || abs(trigs[t]._ty - y) > 18;
				for (int k = 0; k < 25 && bOpen; k++)
					bOpen = MonstPlace(x + k % 5 - 2, y + k / 5 - 2) && !dObject[x + k % 5 - 2][y + k / 5 - 2];
				if (!bOpen)
					continue;
				IblisSpawn &tSpawn = pRequest->pSpawns[pRequest->nSpawns++];
				tSpawn.szMonster = "Fleshdoom";
				tSpawn.nX = x;
				tSpawn.nY = y;
				char szAt[64];
				snprintf(szAt, sizeof(szAt), "Fleshdoom stands at %d,%d", x, y);
				gpEngine->Log(szAt);
				break;
			}
		}
		const int nMonsterSpawns = pRequest->nSpawns;
		/* the objects (objects.cpp InitObjects, themes.cpp CreateThemeRooms), each as "object:<its row>" (Iblis-Engine
		 * 0099); a kind the Darkening has no row for is left out */
		int nNoRow = 0;
		{
			std::lock_guard<std::mutex> tGuard(TrappedLock());
			TrappedSquares()[((unsigned long long)(unsigned)pRequest->nLevelId << 32) | pRequest->nGameSeed].clear();
		}
		for (int a = 0; a < nobjects; a++)
			if (object[objectactive[a]]._oTrapFlag)
				NoteTrap(pRequest->nLevelId, pRequest->nGameSeed, object[objectactive[a]]._ox, object[objectactive[a]]._oy, true);
		for (int a = 0; a < nobjects && pRequest->nSpawns < IBLIS_POPULATE_MAX; a++) {
			const ObjectStruct &tObject = object[objectactive[a]];
			const int ot = tObject._otype;
			const char *szRow = ObjectRowAt(ot, DungeonLevel(nLevel));
			if (!szRow) {
				nNoRow++;
				continue;
			}
			if (QuestSquare(tObject._ox, tObject._oy))   /* a quest's own object comes there */
				continue;
			IblisSpawn &tSpawn = pRequest->pSpawns[pRequest->nSpawns++];
			tSpawn.szMonster = szRow;
			tSpawn.nX = tObject._ox;
			tSpawn.nY = tObject._oy;
			if (ot == OBJ_BLOODFTN || ot == OBJ_PURIFYINGFTN || ot == OBJ_MURKYFTN || ot == OBJ_TEARFTN) {   /* a fountain, for -modlog */
				char szObject[120];
				snprintf(szObject, sizeof(szObject), "  fountain %s at %d,%d", szRow + 7, tSpawn.nX, tSpawn.nY);
				gpEngine->Log(szObject);
			}
			if (ot == OBJ_LAZSTAND || ot == OBJ_SWITCHSKL || ot == OBJ_BLINDBOOK || ot == OBJ_STEELTOME) {   /* a quest's piece, for -modlog (a switch with its group) */
				char szObject[120];
				if (ot == OBJ_BLINDBOOK || ot == OBJ_STEELTOME)
					snprintf(szObject, sizeof(szObject), "  quest object %s at %d,%d, the piece at %d,%d", szRow + 7, tSpawn.nX, tSpawn.nY, setpc_x, setpc_y);
				else
				snprintf(szObject, sizeof(szObject), ot == OBJ_SWITCHSKL ? "  quest object %s at %d,%d, group %d" : "  quest object %s at %d,%d",
				    szRow + 7, tSpawn.nX, tSpawn.nY, tObject._oVar8);
				gpEngine->Log(szObject);
			}
		}
		/* the floor's items (DarkeningInitItems), each as "item:<code>:<item level>" (Iblis-Engine 0109) */
		static std::vector<std::string> aItemEntries;   // the plan's texts outlive the call
		aItemEntries.clear();
		for (const FloorItem &t : FloorItems()) {
			const char *szCode = ItemCode(t.nIndex);
			if (szCode)
				aItemEntries.push_back(std::string("item:") + szCode + ":" + std::to_string(ItemLevel(DungeonLevel(nLevel))));
		}
		const int nObjectSpawns = pRequest->nSpawns - nMonsterSpawns;
		int nItemSpawns = 0;
		for (size_t k = 0, n = 0; k < FloorItems().size() && n < aItemEntries.size() && pRequest->nSpawns < IBLIS_POPULATE_MAX; k++) {
			if (!ItemCode(FloorItems()[k].nIndex))
				continue;
			IblisSpawn &tSpawn = pRequest->pSpawns[pRequest->nSpawns++];
			tSpawn.szMonster = aItemEntries[n++].c_str();
			tSpawn.nX = FloorItems()[k].nX;
			tSpawn.nY = FloorItems()[k].nY;
			nItemSpawns++;
			char szItem[120];
			snprintf(szItem, sizeof(szItem), "  floor item %s (%s) at %d,%d", tSpawn.szMonster, AllItemsList[FloorItems()[k].nIndex].iName, tSpawn.nX, tSpawn.nY);
			gpEngine->Log(szItem);
		}
		char szLine[240];
		snprintf(szLine, sizeof(szLine), "monsters of dungeon level %d (game seed %u, difficulty %d): %d placed, %d types, %d with no row; %d objects, %d with no row; %d floor items",
		    nLevel, pRequest->nGameSeed, pRequest->nDifficulty, nMonsterSpawns, nummtypes, nMissing,
		    nObjectSpawns, nNoRow, nItemSpawns);
		gpEngine->Log(szLine);
		std::string sTypes = "  types:";
		for (int t = 0; t < nummtypes; t++)
			sTypes += std::string(t ? ", " : " ") + Monsters[t].MData->mName;
		gpEngine->Log(sTypes.c_str());
		return 1;
	} catch (const Fatal &tFatal) {
		char szLine[320];
		snprintf(szLine, sizeof(szLine), "darkening.monsters, level %d: %s", nLevel, tFatal.szText);
		gpEngine->Log(szLine);
		return 0;
	}
}

/* ---- the monsters' AI (monster.ai): d1<ai>, a monai.txt row per Diablo AI (tools/monster_pack.py) ----
 *
 * Diablo's own routines (monster.cpp AiProc, MAI_Zombie ... MAI_BoneDemon) think for each monster, as Diablo's
 * ProcessMonsters calls them for a standing monster: the level and its monsters are made again from the game's seed
 * as the populate made them (LoadAiLevel), and the monster has the slot in Diablo's table of the one it was placed as
 * (AiSlot; one Diablo didn't place gets a new slot from InitMonster), with its target as player 0 where the engine
 * sees it. The others stand in dMonster where they last thought, so the routines that look at a pack see it (the
 * Fallen's rally, a unique's pack, GroupUnity), and a death (MonsterDied) takes one out as Diablo's kill does. What
 * the routine starts is what the monster does: a walk goes to the square Diablo's walk would end on, an attack is an
 * attack, a special attack the special, a delay stands that long (Diablo's 20 ticks a second as the engine's 25);
 * ranged attacks (missiles) wait on the spells (the monster stands); every other mode stands a moment and thinks
 * again. */
/* monster.cpp's own, which its header doesn't declare */
int AddMonsterType(int type, int placeflag);
BOOL MAI_Path(int i);
void GroupUnity(int i);
extern void (*AiProc[])(int i);


static int MonsterType(const char *szClass, int *pUnique)
{
	*pUnique = 0;
	MonsterRow(0, "");   // reads monster_rows.txt
	static std::map<std::string, int> aTypes;
	const auto Lower = [](std::string s) {   // the game gives the row's Id in lower case
		for (char &c : s)
			c = (char)tolower((unsigned char)c);
		return s;
	};
	if (aTypes.empty()) {   // a name, and "name (n)" for the n-th type of that name (the goatman archers share theirs)
		for (int i = 0; i < NUM_MTYPES; i++) {
			if (!monsterdata[i].mName)
				continue;
			std::string sKey = Lower(monsterdata[i].mName);
			for (int n = 2; aTypes.count(sKey); n++)
				sKey = Lower(monsterdata[i].mName) + " (" + std::to_string(n) + ")";
			aTypes.emplace(sKey, i);
		}
	}
	/* the row's name in Diablo: its Id, "darkening:" taken off; "name (n)" is the n-th of that name */
	std::string sName = Lower(szClass);
	if (sName.compare(0, 10, "darkening:") == 0)
		sName = sName.substr(10);
	if (sName == "fleshdoom")
		sName = "blood knight";   /* the cut boss has Hellfire's Flesh Thing's body (tools/old_butcher.py) and a Blood Knight's mind, which Diablo 1.09's levels know too */
	if (sName == "izual")
		sName = "balrog";   /* the Fallen Angel's: a Balrog's mind and fire */
	auto it = aTypes.find(sName);
	if (it != aTypes.end())
		return it->second;
	const size_t n = sName.rfind(" (");
	if (n != std::string::npos && sName.back() == ')')
		sName = sName.substr(0, n);
	it = aTypes.find(sName);
	if (it != aTypes.end())
		return it->second;
	for (int u = 0; UniqMonst[u].mtype != -1; u++) {
		if (sName == Lower(UniqMonst[u].mName)) {
			*pUnique = u + 1;
			return UniqMonst[u].mtype;
		}
	}
	return -1;
}

/* a monstats row's kind in Diablo (MC_UNDEAD 0, MC_DEMON 1, MC_ANIMAL 2; -1 for none), for darkening_spells.cpp */
int DarkeningMonsterKind(const char *szClass)
{
	int nUnique = 0;
	const int nType = szClass ? MonsterType(szClass, &nUnique) : -1;
	return nType >= 0 && nType < NUM_MTYPES ? monsterdata[nType].mMonstClass : -1;
}

/* whether Hellfire's Berserk passes over a monstats row's monster: a unique monster of Diablo's (UniqMonst) or Diablo
 * himself (AI_DIABLO), as AddBerserk does, for darkening_spells.cpp */
int DarkeningMonsterNoBerserk(const char *szClass)
{
	int nUnique = 0;
	const int nType = szClass ? MonsterType(szClass, &nUnique) : -1;
	if (nUnique > 0 || (nType >= 0 && nType < NUM_MTYPES && monsterdata[nType].mAi == AI_DIABLO))
		return 1;
	/* a unique whose name is also a type's (The Butcher's MT_CLEAVER): MonsterType finds the type first */
	const auto Lower = [](std::string t) {
		for (char &c : t)
			c = (char)tolower((unsigned char)c);
		return t;
	};
	std::string sName = Lower(szClass ? szClass : "");
	if (sName.compare(0, 10, "darkening:") == 0)
		sName = sName.substr(10);
	for (int u = 0; UniqMonst[u].mtype != -1; u++)
		if (sName == Lower(UniqMonst[u].mName))
			return 1;
	return 0;
}

/* whether Diablo always hits back a monstats row's monster (the Hidden, Stalker, Unseen and Illusion Weaver: M_StartHit) */
int DarkeningMonsterAlwaysHitBack(const char *szClass)
{
	int nUnique = 0;
	const int nType = szClass ? MonsterType(szClass, &nUnique) : -1;
	return nType >= MT_SNEAK && nType <= MT_ILLWEAV;
}

static void MakeLevel(int nLevel, unsigned int nGameSeed, int nDifficulty, int *pnAfterMonsters, int *pnBeforeThemes);

/* Diablo's level for thinking, made again as the populate made it (MakeLevel): its monster table is Diablo's own, so
 * each unit takes the slot of the monster it was placed as (AiSlot), with that monster's pack (leader, packsize) and
 * its square in dMonster, where Diablo's routines look for the others: the Fallen's rally and flight, a unique's pack
 * keeping together (GroupUnity, DirOK) */
/* how far Lazarus's lair is open in a game (by its seed), for the monsters' copy of it too: 1 and 2 the two books' halves (OperateBook), 4 the altar room
 * (Obj_Circle), 8 the south (MAI_Lazurus, his speech over), from when he and his two fight (var1 6). nStage -1 asks, 0 forgets, else added */
int DarkeningLairStage(unsigned int nSeed, int nStage)
{
	static std::map<unsigned int, int> tStages;
	if (nStage == 0)
		tStages.erase(nSeed);
	else if (nStage > 0)
		tStages[nSeed] |= nStage;
	const auto it = tStages.find(nSeed);
	return it == tStages.end() ? 0 : it->second;
}
void ObjChangeMapResync(int x1, int y1, int x2, int y2);
static void OpenLair(int nStage)
{
	static const int kRanges[4][4] = { { 1, 1, 9, 10 }, { 11, 1, 20, 10 }, { 7, 11, 13, 18 }, { 1, 18, 20, 24 } };   /* AddVileObjs's, and MAI_Lazurus's */
	for (int i = 0; i < 4; i++)
		if (nStage & (1 << i))
			ObjChangeMapResync(kRanges[i][0], kRanges[i][1], kRanges[i][2], kRanges[i][3]);
}
static int LoadAiLevel(int nLevelId, unsigned int nSeed, int nDifficulty)
{
	const auto it = gaLevelParams.find(nLevelId);
	if (it == gaLevelParams.end())
		return 0;
	const char *szParam = it->second.c_str();
	const int nLevel = ParamLevel(szParam);
	if (gtAi.nLevelId == nLevelId && gtAi.nSeed == nSeed && gtAi.nDifficulty == nDifficulty) {
		DunSizeOf(nLevel);
		return 1;
	}
	if ((nLevel < 1 || nLevel > 24) && !IsSetLevel(nLevel))
		return 0;
	try {
		int nAfterMonsters, nBeforeThemes;
		MakeLevel(nLevel, nSeed, nDifficulty, &nAfterMonsters, &nBeforeThemes);
		currlevel = DungeonLevel(nLevel);
		leveltype = InitLevelType(nLevel);
	} catch (const Fatal &) {
		gtAi.nLevelId = -1;
		return 0;
	}
	if (nLevel == SET_LEVEL + SL_VILEBETRAYER) {
		const int nStage = DarkeningLairStage(nSeed, -1);
		OpenLair(nStage);
		if (nStage & 8) {
			quests[Q_BETRAYER]._qvar1 = 6;
			for (int a = 0; a < nummonsters; a++) {
				MonsterStruct &m = monster[monstactive[a]];
				if (m._uniqtype - 1 == UMT_LAZURUS || m._uniqtype - 1 == UMT_RED_VEX || m._uniqtype - 1 == UMT_BLACKJADE) {
					m._mgoal = MGOAL_NORMAL;
					m._msquelch = UCHAR_MAX;
					m.mtalkmsg = 0;
				}
			}
		}
	}
	gtAi.nLevelId = nLevelId;
	gtAi.nSeed = nSeed;
	gtAi.nDifficulty = nDifficulty;
	gtAi.nVisionX = gtAi.nVisionY = -1;   /* the level made again has no vision marked */
	gtAi.aLastThink.clear();
	gtAi.aStands.clear();
	gtAi.aFadingOut.clear();
	if (++gtAi.nLoads <= 20 || gtAi.nLoads % 100 == 0) {
		char szLine[128];
		snprintf(szLine, sizeof(szLine), "level %d made again for Diablo's AI (%d times)", nLevelId, gtAi.nLoads);
		gpEngine->Log(szLine);
	}
	gtAi.aSlots.clear();
	gtAi.aPlanned.assign(MAXMONSTERS, 0);
	gtAi.aDead.assign(MAXMONSTERS, 0);
	for (int a = 0; a < nummonsters; a++) {   // the ones the populate placed (PlaceMonsters)
		const int m = monstactive[a];
		if (m >= MAX_PLRS && !(monster[m]._mx == 1 && monster[m]._my == 0) && !(monster[m]._mx == 0 && monster[m]._my == 0))
			gtAi.aPlanned[m] = 1;
	}
	return 1;
}

/* the planned monster of that type (and unique) nearest the square, within nRange squares, that no unit has; -1 for
 * none */
static int PlannedNear(int nType, int nUnique, int nX, int nY, int nRange)
{
	int nBest = -1, nBestDist = nRange + 1;
	for (int a = 0; a < nummonsters; a++) {
		const int m = monstactive[a];
		if (!gtAi.aPlanned[m] || gtAi.aDead[m] || !monster[m].MType || monster[m].MType->mtype != nType
		    || (nUnique && monster[m]._uniqtype != nUnique))
			continue;
		const int dx = abs(monster[m]._mx - nX), dy = abs(monster[m]._my - nY);
		const int d = dx > dy ? dx : dy;
		if (d < nBestDist) {
			nBestDist = d;
			nBest = m;
		}
	}
	return nBest;
}

static int AiSlot(const IblisMonster *pMonster, int nX, int nY)
{
	const auto it = gtAi.aSlots.find(pMonster->nUnitId);
	if (it != gtAi.aSlots.end())
		return it->second;
	int nUnique;
	const int nType = MonsterType(pMonster->szClass, &nUnique);
	if (nType < 0)
		return -1;
	/* the monster it was placed as: Diablo's slot, pack and all */
	const int nPlanned = PlannedNear(nType, nUnique, nX, nY, 4);
	if (nPlanned >= 0) {
		gtAi.aPlanned[nPlanned] = 0;
		gtAi.aSlots[pMonster->nUnitId] = nPlanned;
		return nPlanned;
	}
	int nIndex = -1;
	for (int t = 0; t < nummtypes; t++)
		if (Monsters[t].mtype == nType)
			nIndex = t;
	if (nIndex < 0) {
		if (nummtypes >= MAX_LVLMTYPES)
			return -1;
		nIndex = AddMonsterType(nType, PLACE_SCATTER);
	}
	/* one Diablo didn't place (a sarcophagus's skeleton, a test's): the next free slot, as AddMonster takes it, or a dead
	 * one's when the table is full */
	int i = -1;
	if (nummonsters < MAXMONSTERS) {
		i = monstactive[nummonsters++];
	} else {
		for (int a = 0; a < nummonsters && i < 0; a++)
			if (gtAi.aDead[monstactive[a]])
				i = monstactive[a];
		if (i < 0)
			return -1;
		for (auto s = gtAi.aSlots.begin(); s != gtAi.aSlots.end(); ++s)
			if (s->second == i) {
				gtAi.aSlots.erase(s);
				break;
			}
	}
	gtAi.aDead[i] = 0;
	gtAi.aPlanned[i] = 0;
	InitMonster(i, random_(90, 8), nIndex, nX, nY);
	if (nUnique)
		monster[i]._uniqtype = nUnique;
	gtAi.aSlots[pMonster->nUnitId] = i;
	return i;
}

/* Iblis-Engine 0429: a mode's animation alone, and a state on the thinking monster. An older engine has neither: the
 * fades are then a moment's standing, and the hidden show */
static bool FadesPlay()
{
	return gpEngine->nSize >= (int)(offsetof(IblisEngine, AiState) + sizeof(void *)) && gpEngine->AiAnimate && gpEngine->AiState;
}

/* The Butcher of his old chamber: his mind is Diablo's (MAI_Cleaver: at the player, and a blow beside him), but he runs at one more than
 * four squares off, and below half his life he rages for good: always at a run, his blow the quick one (A2). 1 when he has acted */
static int ButcherBlow(const IblisMonster *pMonster, const MonsterStruct &m)
{
	if (pMonster->szClass && !_stricmp(pMonster->szClass, "Fleshdoom"))   /* Shadowfang's demon, "cruel and quick": he runs at one more than three squares off */
		return (m._mmode == MM_WALK || m._mmode == MM_WALK2 || m._mmode == MM_WALK3) && pMonster->nTargetId && pMonster->nTargetDistance > 6 && gpEngine->AiApproach(1);
	if (!pMonster->szClass || _stricmp(pMonster->szClass, "The Butcher (3)"))
		return 0;
	const bool bRage = pMonster->nHitPoints * 2 <= pMonster->nMaxHitPoints;
	if (bRage && pMonster->pMemory && !pMonster->pMemory[0]) {
		pMonster->pMemory[0] = 1;
		gpEngine->Log("the Butcher rages");
	}
	if (m._mmode == MM_ATTACK)
		return bRage && gpEngine->AiAttack(IBLIS_MODE_ATTACK2);
	if (m._mmode == MM_WALK || m._mmode == MM_WALK2 || m._mmode == MM_WALK3)
		return pMonster->nTargetId && (bRage || pMonster->nTargetDistance > 8) && gpEngine->AiApproach(1);
	return 0;
}

static void Think(const IblisMonster *pMonster)
{
	const int nX = (pMonster->nX - pMonster->nOriginX) >> 1, nY = (pMonster->nY - pMonster->nOriginY) >> 1;
	if (!LoadAiLevel(pMonster->nLevelId, pMonster->nSeed, pMonster->nDifficulty) || nX < 0 || nY < 0 || nX >= MAXDUNX || nY >= MAXDUNY) {
		static int nWarned;
		if (nWarned++ < 3) {
			char szLine[200];
			snprintf(szLine, sizeof(szLine), "%s can't think as Diablo's: level %d (param %s) at %d,%d from %d,%d", pMonster->szClass,
			    pMonster->nLevelId, gaLevelParams.count(pMonster->nLevelId) ? gaLevelParams[pMonster->nLevelId].c_str() : "unknown",
			    pMonster->nX, pMonster->nY, pMonster->nOriginX, pMonster->nOriginY);
			gpEngine->Log(szLine);
		}
		gpEngine->AiIdle(20);
		return;
	}
	int i;
	try {
		SetRndSeed(gpEngine->AiRandom(0x7FFFFFFF));
		i = AiSlot(pMonster, nX, nY);
		if (i < 0) {
			gpEngine->AiIdle(20);
			return;
		}
		MonsterStruct &m = monster[i];
		/* where the engine has it, standing: off its last square in dMonster, onto this one */
		if (m._mx >= 0 && m._my >= 0 && m._mx < MAXDUNX && m._my < MAXDUNY && dMonster[m._mx][m._my] == i + 1)
			dMonster[m._mx][m._my] = 0;
		m._mx = m._mfutx = m._moldx = nX;
		m._my = m._mfuty = m._moldy = nY;
		m._mmode = MM_STAND;
		m._menemy = 0;
		m._mFlags &= ~MFLAG_TARGETS_MONSTER;
		if (pMonster->nMaxHitPoints > 0) {
			const int nWas = m._mhitpoints;
			m._mhitpoints = (int)((long long)m._mmaxhp * pMonster->nHitPoints / pMonster->nMaxHitPoints);
			/* hit since it last thought (M_StartHit: the Hidden and their kin by any blow, the others by their level +
			 * 3): it stands from that, not from what it was doing. MAI_Sneak retreats after it */
			const int nDamage = nWas - m._mhitpoints;
			if (gtAi.aLastThink.count(i) && nDamage > 0
			    && (m.MType->mtype >= MT_SNEAK && m.MType->mtype <= MT_ILLWEAV || nDamage >> 6 >= m.mLevel + 3)) {
				m._mVar1 = MM_GOTHIT;
				m._mVar2 = 0;
				gtAi.aFadingOut.erase(i);   /* it broke off the fade */
			}
		}
		if (gtAi.aFadingOut.erase(i) && !(m.MType->mtype >= MT_INCIN && m.MType->mtype <= MT_HELLBURN))
			m._mFlags |= MFLAG_HIDDEN;   /* M_DoFadeout, its animation played */
		m._mFlags &= ~MFLAG_LOCK_ANIMATION;
		dMonster[nX][nY] = i + 1;
		/* its target, player 0 */
		int nPX = -1, nPY = -1;
		PlayerStruct &p = plr[0];
		if (pMonster->nTargetId) {
			nPX = (pMonster->nTargetX - pMonster->nOriginX) >> 1;
			nPY = (pMonster->nTargetY - pMonster->nOriginY) >> 1;
			if (nPX < 0 || nPY < 0 || nPX >= MAXDUNX || nPY >= MAXDUNY)
				nPX = nPY = -1;
		}
		/* what the player sees, as Diablo marks it each tick (DoVision from his square, his light radius 10, dFlags'
		 * BFLAG_VISIBLE): what wakes a monster (ProcessMonsters) and what MAI_Zombie and the talking uniques wait for.
		 * Made again when he has moved; the engine's target is the player, seen by Diablo II's rule (in its range,
		 * nothing in the way), so it gives his square (2026-12-14: without it no square was ever visible, and the
		 * zombies never walked) */
		if (nPX >= 0 && (nPX != gtAi.nVisionX || nPY != gtAi.nVisionY)) {
			if (gtAi.nVisionX >= 0)
				DoUnVision(gtAi.nVisionX, gtAi.nVisionY, 10);
			DoVision(nPX, nPY, 10, FALSE, TRUE);
			gtAi.nVisionX = nPX;
			gtAi.nVisionY = nPY;
		}
		/* _msquelch falls by one a Diablo tick (50 ms) out of sight: the time since the monster last thought */
		const unsigned long nNow = GetTickCount();
		const auto itLast = gtAi.aLastThink.find(i);
		int nTicks = itLast == gtAi.aLastThink.end() ? 1 : (int)((nNow - itLast->second) / 50);
		if (nTicks < 1)
			nTicks = 1;
		gtAi.aLastThink[i] = nNow;
		/* Diablo's monster knows where the player is (M_Enemy: his square, seen or not) and hunts him while
		 * _msquelch lasts: with no target from the engine, the nearest player's square on its level (Iblis-Engine
		 * 0383's nEnemyX, nEnemyY); an older engine gives none, and then the square it last saw him on */
		if (nPX < 0 && m._msquelch != 0) {
			if (pMonster->nSize >= (int)(offsetof(IblisMonster, nEnemyY) + sizeof(int)) && pMonster->nEnemyId) {
				nPX = (pMonster->nEnemyX - pMonster->nOriginX) >> 1;
				nPY = (pMonster->nEnemyY - pMonster->nOriginY) >> 1;
			} else {
				nPX = m._lastx;
				nPY = m._lasty;
			}
			if (nPX < 0 || nPY < 0 || nPX >= MAXDUNX || nPY >= MAXDUNY)
				nPX = nPY = -1;
		}
		p.plractive = nPX >= 0;
		p.plrlevel = currlevel;
		p._pHitPoints = p._pMaxHP = nPX >= 0 ? 64 : 0;
		p._pmode = PM_STAND;
		if (nPX >= 0) {
			p._px = p._pfutx = p._poldx = nPX;
			p._py = p._pfuty = p._poldy = nPY;
			dPlayer[nPX][nPY] = 1;
			m._menemyx = nPX;
			m._menemyy = nPY;
		}
		/* MAI_Sneak stands still on a square without light (dLight at lightmax), and the level made again has the
		 * Cathedral's whole (drlg_l1.cpp fills it) without any: the player's, 11 squares (LightLvls[10], his
		 * _pLightRad), so the Hidden there never did a thing (the owner, 2026-12-17). Torches' isn't counted. */
		{
			const int dx = nX - nPX, dy = nY - nPY;
			dLight[nX][nY] = nPX >= 0 && dx * dx + dy * dy <= 113 ? 0 : lightmax;   /* below 14.5 of 15 at 10.63 */
		}
		/* ProcessMonsters: a monster on a square the player sees wakes, and notes where he is; else it calms */
		if (pMonster->nTargetId && (dFlags[nX][nY] & BFLAG_VISIBLE)) {
			m._msquelch = UCHAR_MAX;
			m._lastx = nPX;
			m._lasty = nPY;
		} else if (m._msquelch != 0 && m._mAi != MT_DIABLO) {   /* Diablo's own bug kept: _mAi for the type */
			m._msquelch = m._msquelch > nTicks ? (BYTE)(m._msquelch - nTicks) : 0;
		}
				GroupUnity(i);   /* ProcessMonsters' after each finished mode: its pack (Diablo's own leader and packsize) */
		if (!(m._mFlags & MFLAG_SEARCH) || !MAI_Path(i))
			AiProc[m._mAi](i);
		/* the squares the table marked go back as they were */
		if (nPX >= 0)
			dPlayer[nPX][nPY] = 0;
		for (int dx = -2; dx <= 2; dx++)
			for (int dy = -2; dy <= 2; dy++)
				if (nX + dx >= 0 && nY + dy >= 0 && nX + dx < MAXDUNX && nY + dy < MAXDUNY && abs(dMonster[nX + dx][nY + dy]) == i + 1)
					dMonster[nX + dx][nY + dy] = 0;
		dMonster[nX][nY] = i + 1;   /* where the others see it until it thinks again */
	} catch (const Fatal &) {
		gpEngine->AiIdle(20);
		return;
	}
	MonsterStruct &m = monster[i];
	const auto Square = [&](int sq, int origin) { return origin + 2 * sq + 1; };
	static int nLogged, nRangedLogged;
	const bool bRanged = m._mmode == MM_RATTACK || m._mmode == MM_RSPATTACK;
	if (nLogged < 40 || (bRanged && nRangedLogged++ < 20)) {   // the first thinks of a game (and ranged ones), for -modlog
		static const char *const kModes[] = { "stands", "walks", "walks", "walks", "attacks", "is hit", "dies", "special attack",
			"fades in", "fades out", "ranged attack", "special stand", "ranged special", "delays", "charges", "stone", "heals", "talks" };
		char szLine[200];
		char szMissile[24] = "";
		if (bRanged)
			snprintf(szMissile, sizeof(szMissile), " (missile %d)", m._mVar1);
		snprintf(szLine, sizeof(szLine), "%s (Diablo AI %d) at %d,%d, target %s: %s%s%s", pMonster->szClass, m._mAi, nX, nY,
		    pMonster->nTargetId ? "in sight" : "none", (unsigned)m._mmode < 18 ? kModes[m._mmode] : "?",
		    m._mmode == MM_DELAY ? " (delay)" : "", szMissile);
		gpEngine->Log(szLine);
		nLogged++;
	}
	if (FadesPlay())   /* hidden: not drawn and not under the cursor, as scrollrt.cpp and cursor.cpp */
		gpEngine->AiState("invis", m._mFlags & MFLAG_HIDDEN ? 1 : 0);
	if (ButcherBlow(pMonster, m)) {
		if (m._mmode != MM_STAND) {
			m._mVar1 = m._mmode;
			m._mVar2 = 0;
		}
		m._mmode = MM_STAND;
		return;
	}
	switch (m._mmode) {
	case MM_FADEIN:
	case MM_FADEOUT: {   /* the special animation, or it backwards (MFLAG_LOCK_ANIMATION): mode S2, made by
		              * tools/monster_fades.py */
		const bool bBack = (m._mFlags & MFLAG_LOCK_ANIMATION) != 0;
		const int nFaceX = pMonster->nX + 4 * offset_x[m._mdir], nFaceY = pMonster->nY + 4 * offset_y[m._mdir];
		if (m._mmode == MM_FADEOUT)
			gtAi.aFadingOut.insert(i);
		if (!FadesPlay() || !(bBack && gpEngine->AiAnimate(IBLIS_MODE_SKILL2, nFaceX, nFaceY)) && !gpEngine->AiAnimate(IBLIS_MODE_SKILL1, nFaceX, nFaceY))
			gpEngine->AiIdle(5);
		break;
	}
	case MM_WALK:
	case MM_WALK2:
	case MM_WALK3:
		if (!gpEngine->AiWalkTo(Square(m._mfutx, pMonster->nOriginX), Square(m._mfuty, pMonster->nOriginY), 0))
			gpEngine->AiIdle(5);
		break;
	case MM_ATTACK:
		if (!gpEngine->AiAttack(IBLIS_MODE_ATTACK1))
			gpEngine->AiApproach(0);
		break;
	case MM_RATTACK:   // the attack animation, its missile on the hit frame: the row's A2 and MissA2 (missile_pack.py)
		if (!gpEngine->AiAttack(IBLIS_MODE_ATTACK2))
			gpEngine->AiIdle(5);
		break;
	case MM_SATTACK:
	case MM_RSPATTACK:   // the special animation; ranged, the row's MissS1
		if (!gpEngine->AiAttack(IBLIS_MODE_SKILL1) && !gpEngine->AiAttack(IBLIS_MODE_ATTACK1))
			gpEngine->AiIdle(5);
		break;
	case MM_DELAY:
		gpEngine->AiIdle(m._mVar2 > 0 ? (m._mVar2 * 25 + 19) / 20 : 5);
		break;
	case MM_CHARGE:
		if (!gpEngine->AiApproach(1))
			gpEngine->AiIdle(5);
		break;
	default:   // standing (no target), healing, talking: thinking again next frame, as Diablo's AI runs each
		// tick for a standing monster (many of its AIs act on a chance each tick; MAI_Zombie's walk, for one), where
		// 5 frames between had them start four times less often (2026-12-14)
		gpEngine->AiIdle(1);
		break;
	}
	/* the mode ends standing, as Diablo's M_StartStand ends each: _mVar1 keeps the mode just done (MAI_SkelSd,
	 * MAI_Scav and the rest attack straight after a delay: "_mVar1 == MM_DELAY"; without it a skeleton beside the
	 * player chose a delay four times in five, 2026-12-14), _mVar2 back to 0 */
	if (m._mmode != MM_STAND) {
		m._mVar1 = m._mmode;
		m._mVar2 = 0;
	} else if (++gtAi.aStands[i] % 5) {
		/* M_DoStand counts the ticks it has stood in _mVar2 (50 ms each, four to five thinks): past 20, MAI_Sneak, MAI_Bat,
		 * MAI_SkelBow, MAI_Fat, MAI_Round and others may set out walking. Never counted before 2026-12-17, so from standing
		 * they never did by that rule */
		m._mVar2++;
	}
	m._mmode = MM_STAND;
}

/* quest.event "darkening.packs": a monster died in the level thinking now (IBLIS_QUEST_KILL), as Diablo's
 * MonstStartKill and M2MStartKill tell the rest: its slot is dead and off its square, its pack loses it
 * (M_UpdateLeader), and the Fallen near it flee (M_FallenFear, with Diablo's own bug: the direction is taken from
 * another monster of the table) */
static void MonsterDied(const IblisQuestEvent *pEvent)
{
	if (pEvent->nEvent != IBLIS_QUEST_KILL || gtAi.nLevelId != pEvent->nLevelId || !pEvent->szMonster)
		return;
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	if (nX < 0 || nY < 0 || nX >= MAXDUNX || nY >= MAXDUNY)
		return;
	int i = -1;
	const auto it = gtAi.aSlots.find(pEvent->nUnitId);
	if (it != gtAi.aSlots.end()) {
		i = it->second;
		gtAi.aSlots.erase(it);
	} else {   /* one that never thought, so never moved: the planned monster of its kind on its square or next to it */
		int nUnique;
		const int nType = MonsterType(pEvent->szMonster, &nUnique);
		if (nType >= 0)
			i = PlannedNear(nType, nUnique, nX, nY, 1);
	}
	try {
		if (i >= 0) {
			MonsterStruct &m = monster[i];
			if (m._mx >= 0 && m._my >= 0 && m._mx < MAXDUNX && m._my < MAXDUNY && dMonster[m._mx][m._my] == i + 1)
				dMonster[m._mx][m._my] = 0;
			m._mhitpoints = 0;
			gtAi.aDead[i] = 1;
			gtAi.aPlanned[i] = 0;
			M_UpdateLeader(i);
		}
		M_FallenFear(nX, nY);
	} catch (const Fatal &) {
	}
}

static void Died(const IblisQuestEvent *pEvent)
{
#ifdef HELLFIRE
	const auto it = gaLevelParams.find(pEvent->nLevelId);
	if (it != gaLevelParams.end() && it->second.compare(0, 7, "diablo:") == 0) {
		if (gpfnDiabloDied)
			gpfnDiabloDied(pEvent);
		return;
	}
#endif
	MonsterDied(pEvent);
}

/* a monster on a "diablo:" level thinks in darkening_diablo.dll, whose level is Diablo's */
static void Chase(const IblisMonster *pMonster)
{

#ifdef HELLFIRE
	const auto it = gaLevelParams.find(pMonster->nLevelId);
	if (it != gaLevelParams.end() && it->second.compare(0, 7, "diablo:") == 0) {
		if (LoadDiablo() && gpfnDiabloThink)
			gpfnDiabloThink(pMonster);
		else
			gpEngine->AiIdle(20);
		return;
	}
#endif
	Think(pMonster);
}
static const char *const kAiNames[] = {
	"d1zombie", "d1fat", "d1skelsd", "d1skelbow", "d1scav", "d1rhino", "d1goatmc", "d1goatbow", "d1fallen", "d1magma",
	"d1skelking", "d1bat", "d1garg", "d1cleaver", "d1succ", "d1sneak", "d1storm", "d1fireman", "d1garbud", "d1acid",
	"d1aciduniq", "d1golum", "d1zhar", "d1snotspil", "d1snake", "d1counslr", "d1mega", "d1diablo", "d1lazurus",
	"d1lazhelp", "d1lachdan", "d1warlord", "d1firebat", "d1torchant", "d1horkdmn", "d1lich", "d1archlich", "d1psychorb",
	"d1necromorb", "d1bonedemon",
};

/* monster.drop "darkening.drop": what a monster killed in a Darkening place drops, by Diablo's rules (docs/AUDIT.md
 * 3.3, step 3; Iblis-Engine engine/patches/0089). Ported from Devilution's items.cpp (Hellfire where it differs):
 *   RndItem / RndUItem   nothing (61 %), gold (30 % of the rest), or a base the monster's level reaches, by iRnd;
 *                        a unique monster: a base that isn't gold, misc or food, always made good
 *   SetupAllItems        magic when d100 <= 10 or <= the item level (staves, rings and amulets always); a unique
 *                        monster's item at the level + 4 and a unique on d100 <= 15, else d100 <= 1
 *   CheckUnique          the last unique of the base the level reaches (Diablo's own bug kept: "the last in the
 *                        array always gets chosen")
 *   GetItemPower         prefix, suffix or both, between half the level (at most 25) and the level, Diablo's odds
 *   GetItemAttrs         gold: 5 x level + d(10 x level), level + 16 / + 32 in Nightmare / Hell, + 1/8 in Hell's
 *                        own levels, at most GOLD_MAX_LIMIT
 * The item level is the monster's normal level (MData->mLevel), the base choice its level with the difficulty's.
 * The rolls use the engine's seed for the drop with Diablo's generator. Each item goes to the engine by the
 * Darkening's rows: the base by data/darkening/item_rows.txt (AllItemsList index -> code, tools/engine_pack.py), the
 * affixes by Diablo's names (the two fire-arrow suffixes as the Darkening renamed them), a unique by its name.
 * A book (GetBookSpell): its spell, as the Darkening's book suffix (darkening:book:<spell>).
 * A staff (GetStaffSpell, GetStaffPower): its spell as a charged skill (the Darkening's darkening:<spell>, level 1,
 * Diablo's charges between the spell's staff minimum and maximum; Iblis-Engine 0090), now and then a prefix. */
#ifdef HELLFIRE
/* Hellfire's AllItemsList index of the n-th base of that name and type, for darkening_diablo.dll: its list (Diablo
 * 1.09's) is in another order, and item_rows.txt counts Hellfire's */
extern "C" __declspec(dllexport) int DarkeningHellfireItem(const char *szName, int nType, int nNth)
{
	for (int i = 0; szName && AllItemsList[i].iLoc != ILOC_INVALID; i++)
		if (AllItemsList[i].itype == nType && AllItemsList[i].iName && strcmp(AllItemsList[i].iName, szName) == 0 && nNth-- == 0)
			return i;
	return -1;
}
#endif

/* this library's item index as Hellfire's, which the pack's tables count; -1 for none */
static int HellfireIndex(int nIndex)
{
#ifndef HELLFIRE
	/* this library's index (Diablo 1.09's list) as Hellfire's, which item_rows.txt counts, through darkening.dll */
	{
		typedef int (*HellfireItemFn)(const char *, int, int);
		static HellfireItemFn pfnHellfire;
		if (!pfnHellfire) {
			HMODULE hDarkening = GetModuleHandleA("darkening.dll");
			pfnHellfire = hDarkening ? (HellfireItemFn)GetProcAddress(hDarkening, "DarkeningHellfireItem") : NULL;
		}
		if (nIndex < 0 || !pfnHellfire)
			return -1;
		int nNth = 0;
		for (int i = 0; i < nIndex; i++)
			if (AllItemsList[i].itype == AllItemsList[nIndex].itype && AllItemsList[i].iName && AllItemsList[nIndex].iName
			    && strcmp(AllItemsList[i].iName, AllItemsList[nIndex].iName) == 0)
				nNth++;
		nIndex = pfnHellfire(AllItemsList[nIndex].iName, AllItemsList[nIndex].itype, nNth);
	}
#endif
	return nIndex;
}

static const char *ItemCode(int nIndex)
{
	nIndex = HellfireIndex(nIndex);
	if (nIndex < 0)
		return NULL;
	static std::map<int, std::string> *pCodes;
	if (!pCodes) {
		pCodes = new std::map<int, std::string>();
		unsigned int nSize = 0;
		const char *pText = (const char *)gpEngine->ReadFile("data\\darkening\\item_rows.txt", &nSize);
		for (unsigned int i = 0, nLine = 0; pText && i < nSize; ++nLine) {
			unsigned int j = i;
			while (j < nSize && pText[j] != '\n')
				++j;
			std::string sLine(pText + i, j - i);
			if (!sLine.empty() && sLine.back() == '\r')
				sLine.pop_back();
			const size_t nTab = sLine.find('\t');
			if (nLine > 0 && nTab != std::string::npos)
				(*pCodes)[atoi(sLine.c_str())] = sLine.substr(nTab + 1);
			i = j + 1;
		}
	}
	const auto it = pCodes->find(nIndex);
	return it == pCodes->end() ? NULL : it->second.c_str();
}

/* a monstats Id back to Diablo's monster type, or a unique (data/darkening/monster_rows.txt, Diablo's order) */
static int MonsterOfRow(const char *szId, int *pnUnique)
{
	*pnUnique = -1;
	MonsterRow(-1, "");   // loads the rows
	unsigned int nSize = 0;
	const char *pText = (const char *)gpEngine->ReadFile("data\\darkening\\monster_rows.txt", &nSize);
	for (unsigned int i = 0, nLine = 0; pText && szId && i < nSize; ++nLine) {
		unsigned int j = i;
		while (j < nSize && pText[j] != '\n')
			++j;
		std::string sLine(pText + i, j - i);
		if (!sLine.empty() && sLine.back() == '\r')
			sLine.pop_back();
		const size_t nTab = sLine.find('\t');
		if (nLine > 0 && nTab != std::string::npos && _stricmp(sLine.substr(nTab + 1).c_str(), szId) == 0) {   // the engine's Ids come lower case
			std::string sName = sLine.substr(0, nTab);
			const size_t n = sName.rfind(" (");
			if (n != std::string::npos && sName.back() == ')')
				sName = sName.substr(0, n);
			if ((int)nLine - 1 < NUM_MTYPES && sName == monsterdata[nLine - 1].mName)
				return nLine - 1;
			for (int u = 0; UniqMonst[u].mtype != -1; u++)
				if (sName == UniqMonst[u].mName) {
					*pnUnique = u;
					return UniqMonst[u].mtype;
				}
			return -1;
		}
		i = j + 1;
	}
	return -1;
}

/* data/darkening/affix_keys.txt (tools/engine_pack.py): "table, name, which of that name" (lower case) -> the row's key */
static const std::map<std::string, std::string> *AffixKeys(bool *pbFile)
{
	static std::map<std::string, std::string> *pKeys;
	static bool bFile;
	if (!pKeys) {
		pKeys = new std::map<std::string, std::string>();
		unsigned int nSize = 0;
		const char *pText = (const char *)gpEngine->ReadFile("data\\darkening\\affix_keys.txt", &nSize);
		bFile = pText && nSize;
		for (unsigned int i = 0, nLine = 0; pText && i < nSize; ++nLine) {
			unsigned int j = i;
			while (j < nSize && pText[j] != '\n')
				++j;
			std::string sLine(pText + i, j - i);
			if (!sLine.empty() && sLine.back() == '\r')
				sLine.pop_back();
			const size_t a = sLine.find('\t'), b = a == std::string::npos ? a : sLine.find('\t', a + 1),
			             c = b == std::string::npos ? b : sLine.find('\t', b + 1);
			if (nLine > 0 && c != std::string::npos) {
				std::string sKey = sLine.substr(0, a) + "\t" + sLine.substr(a + 1, b - a - 1) + "\t" + sLine.substr(b + 1, c - b - 1);
				for (char &ch : sKey)
					ch = (char)tolower((unsigned char)ch);
				(*pKeys)[sKey] = sLine.substr(c + 1);
			}
			i = j + 1;
		}
	}
	*pbFile = bFile;
	return pKeys;
}

/* an affix by its row's key, as the books' suffixes ("darkening:book:Healing"): the key, or NULL when the tables don't
 * hold the row (a book whose spell has no book in 1.0); an older pack without the file: the key */
extern "C" const char *DarkeningAffixByName(int bPrefix, const char *szKey)
{
	bool bFile = false;
	const std::map<std::string, std::string> *pKeys = AffixKeys(&bFile);
	if (!bFile || !szKey)
		return szKey;
	std::string sKey = std::string(bPrefix ? "magicprefix" : "magicsuffix") + "\t" + szKey + "\t1";
	for (char &ch : sKey)
		ch = (char)tolower((unsigned char)ch);
	const auto it = pKeys->find(sKey);
	return it == pKeys->end() ? NULL : it->second.c_str();
}

/* Diablo's affix PL_Prefix[nIndex] or PL_Suffix[nIndex] as the key of its row in the Darkening's tables
 * (data/darkening/affix_keys.txt, tools/engine_pack.py): a prefix whose name Diablo II's prefixes use has a
 * "darkening:" key (Diablo's two "Fine" are "darkening:Fine" and "darkening:Fine#2"), and Diablo's two fire-arrow
 * suffixes have the Darkening's names. NULL when the tables don't hold the row yet (deferred.txt: it waits on the
 * engine); an older pack without the file: the name */
extern "C" const char *DarkeningAffixKey(int bPrefix, int nIndex)
{
	const PLStruct *pTable = bPrefix ? PL_Prefix : PL_Suffix;
	if (nIndex < 0)
		return NULL;
	for (int j = 0; j <= nIndex; j++)
		if (pTable[j].PLPower == IPL_INVALID)
			return NULL;
	const PLStruct &pl = pTable[nIndex];
	std::string sName = pl.PLName;
	if (!bPrefix && pl.PLPower == IPL_FIRE_ARROWS)
		sName = strcmp(pl.PLName, "flame") == 0 ? "darkening:flame" : "darkening:fire";
	int nNth = 0;
	for (int j = 0; j <= nIndex; j++)
		if (_stricmp(pTable[j].PLName, pl.PLName) == 0 && (bPrefix || (pTable[j].PLPower == IPL_FIRE_ARROWS) == (pl.PLPower == IPL_FIRE_ARROWS)))
			nNth++;
	bool bFile = false;
	const std::map<std::string, std::string> *pKeys = AffixKeys(&bFile);
	if (!bFile)
		return pl.PLPower == IPL_FIRE_ARROWS && !bPrefix ? (strcmp(pl.PLName, "flame") == 0 ? "darkening:flame" : "darkening:fire") : pl.PLName;
	std::string sKey = std::string(bPrefix ? "magicprefix" : "magicsuffix") + "\t" + sName + "\t" + std::to_string(nNth);
	for (char &ch : sKey)
		ch = (char)tolower((unsigned char)ch);
	const auto it = pKeys->find(sKey);
	return it == pKeys->end() ? NULL : it->second.c_str();
}

/* the uniqueitems.txt row of one of Diablo's uniques: 19 have a name Diablo II's uniques have too, and are "Heirloom ..."
 * there (tools/engine_pack.py, docs/PIPELINE.md); asked for by Diablo's name, the engine gives Diablo II's own */
extern "C" const char *DarkeningUniqueRow(const char *szName)
{
	static const char *const kShared[] = {
		"Heirloom Harlequin Crest",
		"Heirloom Veil of Steel",
		"Heirloom Arkaine's Valor",
		"Heirloom Windforce",
		"Heirloom Eaglehorn",
		"Heirloom Wizardspike",
		"Heirloom Lightsabre",
		"Heirloom Doombringer",
		"Heirloom The Grandfather",
		"Heirloom Hellslayer",
		"Heirloom Messerschmidt's Reaver",
		"Heirloom Baranar's Star",
		"Heirloom The Cranium Basher",
		"Heirloom Schaefer's Hammer",
		"Heirloom The Gladiator's Bane",
		"Heirloom Sparking Mail",
		"Heirloom Blackoak Shield",
		"Heirloom Stormshield",
		"Heirloom Constricting Ring",
	};
	for (const char *szRow : kShared)
		if (strcmp(szRow + 9, szName) == 0)
			return szRow;
	return szName;
}

const StrengthTables &Strength()
{
	static StrengthTables *pTables;
	if (pTables)
		return *pTables;
	pTables = new StrengthTables();
	unsigned int nSize = 0;
	const char *pText = (const char *)gpEngine->ReadFile("data\\darkening\\strength.txt", &nSize);
	for (unsigned int i = 0; pText && i < nSize;) {
		std::vector<std::string> a(1);
		for (; i < nSize && pText[i] != '\n'; i++)
			if (pText[i] == '\t')
				a.push_back("");
			else if (pText[i] != '\r')
				a.back() += pText[i];
		i++;
		if (a[0] == "base" && a.size() >= 5) {
			std::map<int, StrengthTier> &aTier = pTables->aBase[atoi(a[2].c_str()) % 3];
			if (!aTier.count(atoi(a[1].c_str())))   // the first row of an index is Diablo's own, as in item_rows.txt
				aTier[atoi(a[1].c_str())] = { a[3], atoi(a[4].c_str()) };
		} else if ((a[0] == "prefix" || a[0] == "suffix") && a.size() >= 4)
			pTables->aAffix[a[0] == "prefix"][a[1]] = { atoi(a[2].c_str()), a[3] == "1" };
		else if (a[0] == "unique" && a.size() >= 4)
			pTables->aUnique[a[1]] = { a[3], atoi(a[2].c_str()) };
		else if (a[0] == "own" && a.size() >= 5)
			pTables->aOwn[a[4]].push_back(a[1]);
		else if (a[0] == "class" && a.size() >= 6) {
			pTables->aClass[a[1]][atoi(a[2].c_str())] = { a[3], atoi(a[4].c_str()) };
			pTables->aClassKind[a[1]] = a[5];
		}
		else if (a[0] == "area" && a.size() >= 5)
			pTables->aArea[atoi(a[1].c_str())] = { atoi(a[2].c_str()), atoi(a[3].c_str()), atoi(a[4].c_str()) };
		else
			continue;
		pTables->bOn = true;
	}
	return *pTables;
}

/* the level Diablo's base idx is of on Diablo II's scale, in a tier; 0 when the pack has none (a book) */
static int StrengthBase(int idx, int nTier)
{
	const std::map<int, StrengthTier> &aTier = Strength().aBase[nTier];
	const auto it = aTier.find(HellfireIndex(idx));
	return it == aTier.end() ? 0 : it->second.nLevel;
}

/* the row of a unique of Diablo's */
static std::map<std::string, StrengthTier>::const_iterator StrengthUniqueRow(const char *szName)
{
	return Strength().aUnique.find(DarkeningUniqueRow(szName));
}

/* Diablo's affixes by Diablo II's levels: index -> level and whether a rare may have it (level 0: not in the tables) */
static const std::vector<StrengthAffix> &StrengthAffixes(BOOL bPrefix)
{
	static std::vector<StrengthAffix> aLevels[2];
	std::vector<StrengthAffix> &a = aLevels[bPrefix ? 1 : 0];
	const PLStruct *pTable = bPrefix ? PL_Prefix : PL_Suffix;
	if (a.empty())
		for (int j = 0; pTable[j].PLPower != IPL_INVALID; j++) {
			const char *szKey = DarkeningAffixKey(bPrefix, j);
			const auto it = szKey ? Strength().aAffix[bPrefix ? 1 : 0].find(szKey) : Strength().aAffix[0].end();
			a.push_back(!szKey || it == Strength().aAffix[bPrefix ? 1 : 0].end() ? StrengthAffix{ 0, false } : it->second);
		}
	return a;
}

/* Diablo's roll of a prefix and a suffix (DropPower) with Diablo II's levels, or a rare's three to six different powers
 * (their names with a tab between them, Iblis-Engine 0286) */
static int StrengthPower(IblisMonsterDrop *pDrop, int nType, int nLevel, BOOL bGood, BOOL bRare)
{
	static std::string sPrefix, sSuffix;   // the drop is read before the next one is asked
	sPrefix = sSuffix = "";
	const int nMin = nLevel / 2 > 40 ? 40 : nLevel / 2;   // as Diablo's: half the item's level, up to a point
	int nWant[2] = { 0, 0 };   // suffixes, prefixes
	if (bRare) {
		static const int kCounts[8] = { 3, 4, 4, 5, 5, 5, 6, 6 };   // Diablo II's
		for (int n = kCounts[random_(23, 8)]; n > 0; n--) {
			int k = random_(23, 2);
			if (nWant[k] == 3)
				k ^= 1;
			nWant[k]++;
		}
	} else {
		int pre = random_(23, 4), post = random_(23, 3);
		if (pre != 0 && post == 0) {
			if (random_(23, 2) != 0)
				post = 1;
			else
				pre = 0;
		}
		nWant[1] = pre == 0;
		nWant[0] = post != 0;
	}
	if (!bGood && random_(0, 3) != 0)
		bGood = TRUE;
	BYTE goe = GOE_ANY;
	std::set<int> aPowers;
	int nMade = 0;
	for (int k = 1; k >= 0; k--) {
		const PLStruct *pTable = k ? PL_Prefix : PL_Suffix;
		const std::vector<StrengthAffix> &aLevels = StrengthAffixes(k);
		for (int n = 0; n < nWant[k]; n++) {
			std::vector<int> l;
			for (int nLow = nMin; l.empty() && nLow >= 0; nLow = nLow > 0 ? nLow / 2 : -1)   // too few at this level: lower ones
				for (int j = 0; j < (int)aLevels.size(); j++)
					if ((pTable[j].PLIType & nType) && aLevels[j].nLevel > 0 && aLevels[j].nLevel <= nLevel && aLevels[j].nLevel >= nLow
					    && (bRare ? aLevels[j].bRare : !bGood || pTable[j].PLOk) && !aPowers.count(pTable[j].PLPower)
					    && (goe | pTable[j].PLGOE) != (GOE_GOOD | GOE_EVIL) && pTable[j].PLPower != IPL_CHARGES) {
						l.push_back(j);
						if (pTable[j].PLDouble)
							l.push_back(j);
					}
			if (l.empty())
				break;
			const int i = l[random_(23, (int)l.size())];
			aPowers.insert(pTable[i].PLPower);
			if (pTable[i].PLGOE != GOE_ANY)
				goe = pTable[i].PLGOE;
			std::string &sNames = k ? sPrefix : sSuffix;
			sNames += (sNames.empty() ? "" : "\t") + std::string(DarkeningAffixKey(k, i));
			nMade++;
		}
	}
	pDrop->szPrefix = sPrefix.empty() ? NULL : sPrefix.c_str();
	pDrop->szSuffix = sSuffix.empty() ? NULL : sSuffix.c_str();
	return nMade;
}

static int DropPower(int nType, int nMinLevel, int nMaxLevel, BOOL bGood, const char **pszPrefix, const char **pszSuffix)
{
	int pre = random_(23, 4);
	int post = random_(23, 3);
	if (pre != 0 && post == 0) {
		if (random_(23, 2) != 0)
			post = 1;
		else
			pre = 0;
	}
	int l[256];
	BYTE goe = GOE_ANY;
	if (!bGood && random_(0, 3) != 0)
		bGood = TRUE;
	if (pre == 0) {
		int nt = 0;
		for (int j = 0; PL_Prefix[j].PLPower != IPL_INVALID; j++)
			if ((nType & PL_Prefix[j].PLIType) && PL_Prefix[j].PLMinLvl >= nMinLevel && PL_Prefix[j].PLMinLvl <= nMaxLevel
			    && (!bGood || PL_Prefix[j].PLOk) && (nType != PLT_STAFF || PL_Prefix[j].PLPower != IPL_CHARGES) && nt < 255) {
				l[nt++] = j;
				if (PL_Prefix[j].PLDouble && nt < 256)
					l[nt++] = j;
			}
		if (nt != 0) {
			const int i = l[random_(23, nt)];
			*pszPrefix = DarkeningAffixKey(TRUE, i);
			goe = PL_Prefix[i].PLGOE;
		}
	}
	if (post != 0) {
		int nl = 0;
		for (int j = 0; PL_Suffix[j].PLPower != IPL_INVALID; j++)
			if ((PL_Suffix[j].PLIType & nType) && PL_Suffix[j].PLMinLvl >= nMinLevel && PL_Suffix[j].PLMinLvl <= nMaxLevel
			    && (goe | PL_Suffix[j].PLGOE) != (GOE_GOOD | GOE_EVIL) && (!bGood || PL_Suffix[j].PLOk) && nl < 256)
				l[nl++] = j;
		if (nl != 0) {
			const int i = l[random_(23, nl)];
			*pszSuffix = DarkeningAffixKey(FALSE, i);
		}
	}
	return *pszPrefix || *pszSuffix;
}

static int SetupDrop(IblisMonsterDrop *pDrop, int idx, int lvl, int uper, BOOL bGood, int nDlvl);
/* the player a drop is made for (a monster's killer, an object's user), whose uniques are made once each
 * (DarkeningUniqueTaken, darkening_quests.cpp); 0 for none (the rule then doesn't apply) */
static unsigned int gnDropPlayer;
extern "C" int DarkeningUniqueTaken(unsigned int nPlayerId, int nDifficulty, int nUnique, int bMark);
extern "C" __declspec(dllexport) void DarkeningDropFor(unsigned int nPlayerId)
{
	gnDropPlayer = nPlayerId;
}

extern "C" __declspec(dllexport) int DarkeningTypeItemFor(IblisMonsterDrop *pDrop, int nDlvl, unsigned int nSeed, BOOL bOnlyGood, int nItemType, int nMisc);
extern "C" int DarkeningBrainOwed(unsigned int nPlayerId, int nDifficulty);   /* darkening_quests.cpp */

/* a named unique on Diablo II's scale: its own row and base, and the monster's level */
static void StrengthUnique(IblisMonsterDrop *pDrop)
{
	const auto it = Strength().bOn ? StrengthUniqueRow(pDrop->szUnique) : Strength().aUnique.end();
	if (it == Strength().aUnique.end())
		return;
	pDrop->szUnique = it->first.c_str();
	pDrop->szItem = it->second.sCode.c_str();
	pDrop->nItemLevel = pDrop->nLevel > it->second.nLevel ? pDrop->nLevel : it->second.nLevel;
}

static int DropFor(IblisMonsterDrop *pDrop);
static int Drop(IblisMonsterDrop *pDrop)
{
	gnDropPlayer = pDrop->nSize >= (int)(offsetof(IblisMonsterDrop, nPlayerId) + sizeof(unsigned int)) ? pDrop->nPlayerId : 0;
	if (pDrop->szMonster && !_stricmp(pDrop->szMonster, "The Butcher (3)"))
		pDrop->szMonster = "The Butcher (2)";   /* the old chamber's: his Cleaver too (his hoard is darkening_quests.cpp's) */
	else if (pDrop->szMonster && !_stricmp(pDrop->szMonster, "Blacktongue (2)"))
		pDrop->szMonster = "Blacktongue";       /* the Sanctum's two, as Diablo's */
	else if (pDrop->szMonster && !_stricmp(pDrop->szMonster, "Grimspike (2)"))
		pDrop->szMonster = "Grimspike";
	else if (pDrop->szMonster && !_stricmp(pDrop->szMonster, "darkening:Andariel"))
		pDrop->szMonster = "Witchfire the Unholy";
	const int nResult = DropFor(pDrop);
	gnDropPlayer = 0;
	return nResult;
}
static int DropFor(IblisMonsterDrop *pDrop)
{
	int nUnique;
	const int nType = MonsterOfRow(pDrop->szMonster, &nUnique);
	if (nType < 0)
		return 0;   // not a Darkening monster: its treasure class
	/* SpawnLoot (Hellfire 1.01 monster.cpp): these drop in place of SpawnItem's roll. Gharbad a good mace of the dungeon
	 * level (CreateTypeItem(onlygood, ITYPE_MACE)); the Defiler only his Cathedral Map, Na-Krul only his four items (both
	 * made by darkening_quests.cpp's kill event); the Hork Demon a magic or unique amulet of level 13 with the plain
	 * amulet's picture (CreateAmulet, rolled again until it has it); Hork spawn nothing. */
	if (nUnique == UMT_GARBUD) {
		const auto itGarbud = gaLevelParams.find(pDrop->nLevelId);
		const int nGarbudDlvl = itGarbud == gaLevelParams.end() ? 4 : DungeonLevel(ParamLevel(itGarbud->second.c_str()));
		DarkeningTypeItemFor(pDrop, nGarbudDlvl > 0 ? nGarbudDlvl : 4, pDrop->nSeed, TRUE, ITYPE_MACE, IMISC_NONE);
		return 1;
	}
#ifdef HELLFIRE
	if (nUnique == UMT_DEFILER || nUnique == UMT_NAKRUL || nType == MT_NAKRUL || nType == MT_HORKSPWN)
		return 1;   /* nothing here */
	if (nUnique == UMT_HORKDMN) {
		for (unsigned int nTry = 0; nTry < 64; nTry++) {
			IblisMonsterDrop tTry = *pDrop;
			if (!DarkeningTypeItemFor(&tTry, 13, pDrop->nSeed + 7919u * nTry, TRUE, ITYPE_AMULET, IMISC_AMULET))
				break;
			if (tTry.nQuality != IBLIS_QUALITY_UNIQUE) {   /* a unique amulet has its own picture */
				*pDrop = tTry;
				break;
			}
		}
		return 1;
	}
#endif
	const MonsterData &tData = monsterdata[nType];
	/* Diablo's level for its base lists: on Diablo II's scale (strength.h) the monster's own is another, so Diablo's is its
	 * type's and the difficulty's step, and the list is StrengthDrop's to narrow */
	const int nLevel = Strength().bOn ? tData.mLevel + 15 * pDrop->nDifficulty : pDrop->nLevel;
	const auto itParam = gaLevelParams.find(pDrop->nLevelId);
	int nDlvl = itParam == gaLevelParams.end() ? 1 : DungeonLevel(ParamLevel(itParam->second.c_str()));
	if (nDlvl < 1)
		nDlvl = 1;
	gbMaxPlayers = 1;
	SetRndSeed((int)pDrop->nSeed);
	int idx;
	BOOL bGood;
	const BOOL bUniqueMonster = nUnique >= 0 || pDrop->bUnique;
	/* SpawnItem: a monster that isn't unique, killed once Adria has the Black Mushroom, drops the Brain in place of its
	 * roll (the killer from Iblis-Engine 0338) */
	if (!bUniqueMonster && pDrop->nSize >= (int)(offsetof(IblisMonsterDrop, nPlayerId) + sizeof(unsigned int)) && pDrop->nPlayerId
	    && DarkeningBrainOwed(pDrop->nPlayerId, pDrop->nDifficulty)) {
		pDrop->szItem = ItemCode(IDI_BRAIN);
		pDrop->nItemLevel = nDlvl;
		return 1;
	}
	if (bUniqueMonster) {   /* RndUItem (single player: a monster with its own unique drops that) */
		if (tData.mTreasure & 0x8000) {
			const int uid = tData.mTreasure & 0xFFF;
			pDrop->szItem = ItemCode(0);
			for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
				if (AllItemsList[i].iItemId == UniqueItemList[uid].UIItemId) {
					pDrop->szItem = ItemCode(i);
					break;
				}
			pDrop->nItemLevel = tData.mLevel;
			pDrop->nQuality = IBLIS_QUALITY_UNIQUE;
			pDrop->szUnique = DarkeningUniqueRow(UniqueItemList[uid].UIName);
			StrengthUnique(pDrop);
			return 1;
		}
		int ril[512], ri = 0;
		for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++) {
			BOOL ok = AllItemsList[i].iRnd != IDROP_NEVER && nLevel >= AllItemsList[i].iMinMLvl;
			if (AllItemsList[i].itype == ITYPE_MISC || AllItemsList[i].itype == ITYPE_GOLD || AllItemsList[i].itype == ITYPE_FOOD)
				ok = FALSE;
			if (AllItemsList[i].iMiscId == IMISC_BOOK)
				ok = TRUE;
			if (AllItemsList[i].iSpell == SPL_RESURRECT || AllItemsList[i].iSpell == SPL_HEALOTHER)
				ok = FALSE;
			if (ok && ri < 512)
				ril[ri++] = i;
		}
		idx = ril[random_(25, ri)];
		bGood = TRUE;
	} else {   /* RndItem */
		if (tData.mTreasure & 0x8000) {
			const int uid = tData.mTreasure & 0xFFF;
			for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
				if (AllItemsList[i].iItemId == UniqueItemList[uid].UIItemId) {
					pDrop->szItem = ItemCode(i);
					break;
				}
			pDrop->nItemLevel = tData.mLevel;
			pDrop->nQuality = IBLIS_QUALITY_UNIQUE;
			pDrop->szUnique = DarkeningUniqueRow(UniqueItemList[uid].UIName);
			StrengthUnique(pDrop);
			return 1;
		}
		if ((tData.mTreasure & 0x4000) || random_(24, 100) > 40)
			return 1;   // nothing
		if (random_(24, 100) > 25) {
			idx = IDI_GOLD;
		} else {
			int ril[512], ri = 0;
			for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++) {
				if (AllItemsList[i].iRnd == IDROP_DOUBLE && nLevel >= AllItemsList[i].iMinMLvl && ri < 512)
					ril[ri++] = i;
				if (AllItemsList[i].iRnd != IDROP_NEVER && nLevel >= AllItemsList[i].iMinMLvl && ri < 512)
					ril[ri++] = i;
				if (AllItemsList[i].iSpell == SPL_RESURRECT || AllItemsList[i].iSpell == SPL_HEALOTHER)
					ri--;   // Diablo's single-player bug, kept
			}
			if (ri <= 0)
				return 1;
			idx = ril[random_(24, ri)];
		}
		bGood = FALSE;
	}
	return SetupDrop(pDrop, idx, tData.mLevel, bUniqueMonster ? 15 : 1, bGood, nDlvl);
}

/* SetupAllItems and GetItemAttrs for base idx: gold by the dungeon level, else the item at level lvl (uper: a unique's
 * odds, 15 or 1; bGood: Diablo's onlygood) */
static int gnStockClass = -2;   // DarkeningStockItem's: -2 outside it, -1 no class item, else which
static int StrengthDrop(IblisMonsterDrop *pDrop, int idx, int uper, BOOL bGood, int nDlvl)
{
	int nLevel = pDrop->szMonster && pDrop->nLevel > 0 ? pDrop->nLevel : StrengthArea(nDlvl, pDrop->nDifficulty);
	if (nLevel > 99)
		nLevel = 99;
	/* a spellbook, which this pack has none of: another base of the level in its place */
	for (int nTry = 0; nTry < 30 && !StrengthBase(idx, 0); nTry++) {
		std::vector<int> l;
		for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
			if (AllItemsList[i].iRnd != IDROP_NEVER && StrengthBase(i, 0) && StrengthBase(i, 0) <= nLevel
			    && (!bGood || (AllItemsList[i].itype != ITYPE_MISC && AllItemsList[i].itype != ITYPE_FOOD)) && AllItemsList[i].itype != ITYPE_GOLD)
				l.push_back(i);
		if (l.empty())
			return 1;
		idx = l[random_(24, (int)l.size())];
	}
	const ItemDataStruct &tItem = AllItemsList[idx];
	pDrop->szItem = ItemCode(idx);
	if (!pDrop->szItem)
		return 1;
	pDrop->nItemLevel = nLevel;
	pDrop->nQuality = IBLIS_QUALITY_NORMAL;
	int nPlt = 0;
	switch (tItem.itype) {
	case ITYPE_SWORD: case ITYPE_AXE: case ITYPE_MACE: nPlt = PLT_WEAP; break;
	case ITYPE_BOW: nPlt = PLT_BOW; break;
	case ITYPE_SHIELD: nPlt = PLT_SHLD; break;
	case ITYPE_LARMOR: case ITYPE_HELM: case ITYPE_MARMOR: case ITYPE_HARMOR: nPlt = PLT_ARMO; break;
	case ITYPE_RING: case ITYPE_AMULET: nPlt = PLT_MISC; break;
	case ITYPE_STAFF: nPlt = PLT_STAFF; break;
	}
	if (!nPlt || tItem.iMiscId == IMISC_UNIQUE)
		return 1;   // potions, scrolls, runes, oils and the quests' own things
	/* a class's own item now and then in place of the kind of thing it is: one weapon in twenty is the Warrior's flail, one
	 * piece of armour in twenty the Rogue's cloak and one the Monk's wraps, one staff in eight the Sorcerer's */
	const std::map<int, StrengthTier> *pClass = NULL;
	const char *const szKind = nPlt == PLT_WEAP ? "weapon" : nPlt == PLT_STAFF ? "staff" : nPlt == PLT_ARMO ? "armour" : "";
	int nClass = gnStockClass;   // a shop's: the class item asked for, or none
	for (auto it = Strength().aClass.begin(); it != Strength().aClass.end() && !pClass; ++it) {
		const std::string &sKind = Strength().aClassKind.at(it->first);
		if (gnStockClass >= -1 ? nClass-- != 0
		    : (sKind != szKind && !(sKind == "gloves" && nPlt == PLT_ARMO)) || random_(24, nPlt == PLT_STAFF ? 8 : 20) != 0)
			continue;
		if (it->second.count(0) && it->second.at(0).nLevel <= nLevel) {
			pClass = &it->second;
			/* Diablo's powers of its kind; the wraps, those of armour and of rings and amulets */
			nPlt = sKind == "weapon" ? PLT_WEAP : sKind == "staff" ? PLT_STAFF : sKind == "gloves" ? PLT_ARMO | PLT_MISC : PLT_ARMO;
		}
	}
	/* the tier: the best its level reaches half the time, one below a third, the lowest the rest */
	int aTiers[3], nTiers = 0;
	for (int t = 2; t >= 0; t--) {
		const int nBase = !pClass ? StrengthBase(idx, t) : pClass->count(t) ? pClass->at(t).nLevel : 0;
		if (nBase && nBase <= nLevel)
			aTiers[nTiers++] = t;
	}
	const int nPick = random_(24, 6);
	const int nTier = nTiers == 0 ? 0 : aTiers[nTiers == 1 || nPick < 3 ? 0 : nTiers == 2 || nPick < 5 ? 1 : 2];
	const StrengthTier &tTier = pClass ? pClass->at(nTier) : Strength().aBase[nTier].find(HellfireIndex(idx))->second;
	pDrop->szItem = tTier.sCode.c_str();
	/* Diablo's chance of anything magic (SetupAllItems), its level as Diablo's in the three difficulties */
	const int nD1Level = 2 * ItemLevel(nDlvl) + (pDrop->nDifficulty == 1 ? 15 : pDrop->nDifficulty == 2 ? 30 : 0);
	const BOOL bAlways = (nPlt == PLT_STAFF && !pClass) || nPlt == PLT_MISC || bGood || uper == 15;
	const BOOL bMagic = random_(32, 100) <= 10 || random_(33, 100) <= nD1Level || bAlways;
	if (bMagic) {
		/* a unique at Diablo's odds (1 in 100, 15 from a unique monster), the stronger ones rarer, as Diablo II's */
		std::vector<const char *> l;
		for (int j = 0; !pClass && UniqueItemList[j].UIItemId != UITYPE_INVALID; j++) {
			const auto it = StrengthUniqueRow(UniqueItemList[j].UIName);
			if (UniqueItemList[j].UIItemId == tItem.iItemId && it != Strength().aUnique.end() && it->second.nLevel <= nLevel)
				l.push_back(UniqueItemList[j].UIName);
		}
		/* and those Diablo hasn't: Hellfire's cut ones and the unused pictures' (mod/excel/uniques.d2.txt) */
		std::string sOf = std::to_string(HellfireIndex(idx));
		for (const auto &tClass : Strength().aClass)
			if (pClass == &tClass.second)
				sOf = tClass.first;
		const auto itOwn = Strength().aOwn.find(sOf);
		if (itOwn != Strength().aOwn.end())
			for (const std::string &sName : itOwn->second)
				if (Strength().aUnique.count(sName) && Strength().aUnique.at(sName).nLevel <= nLevel)
					l.push_back(sName.c_str());
		if (random_(28, 100) <= uper && !l.empty()) {
			const auto itUnique = StrengthUniqueRow(l[random_(29, (int)l.size())]);
			const StrengthTier &t = itUnique->second;
			if (random_(29, t.nLevel > 60 ? 4 : t.nLevel > 30 ? 2 : 1) == 0) {
				pDrop->nQuality = IBLIS_QUALITY_UNIQUE;
				pDrop->szUnique = itUnique->first.c_str();
				pDrop->szItem = t.sCode.c_str();
				return 1;
			}
		}
	}
	/* Diablo II's item keeps an affix whose level is up to its own less half its base's: so its level here is that much
	 * more, for the affixes chosen by nLevel */
	const int nHalf = tTier.nLevel / 2;
	pDrop->nItemLevel = nLevel + nHalf > 99 ? 99 : nLevel + nHalf;
	const BOOL bRare = bMagic && random_(28, 100) < (uper == 15 ? 20 : bGood ? 8 : 3);
	if (nPlt == PLT_STAFF && !pClass) {   /* its spell, as Diablo's staves have (GetStaffSpell), and now and then more */
		const int l = nD1Level / 2 < 1 ? 1 : nD1Level / 2;
		std::vector<int> aSpells;
		for (int s = SPL_FIREBOLT; s < MAX_SPELLS; s++)
			if (s != SPL_RESURRECT && s != SPL_HEALOTHER && spelldata[s].sStaffLvl != -1 && l >= spelldata[s].sStaffLvl)
				aSpells.push_back(s);
		if (!aSpells.empty()) {
			const int s = aSpells[random_(18, (int)aSpells.size())];
			static char szSkill[64];
			snprintf(szSkill, sizeof(szSkill), "darkening:%s", spelldata[s].sNameText);
			pDrop->szChargedSkill = szSkill;
			pDrop->nChargedLevel = 1 + nLevel / 12;
			pDrop->nCharges = spelldata[s].sStaffMin + random_(19, spelldata[s].sStaffMax - spelldata[s].sStaffMin + 1);
		}
		if (!bRare && !bGood && random_(15, 3) != 0)
			return 1;
	} else if (!bMagic)
		return 1;
	const int nMade = StrengthPower(pDrop, nPlt, nLevel, bGood, bRare);
	if (nMade)
		pDrop->nQuality = bRare && nMade >= 3 ? IBLIS_QUALITY_RARE : IBLIS_QUALITY_MAGIC;
	if (nMade && pDrop->nQuality == IBLIS_QUALITY_MAGIC && bRare) {   // too few powers for a rare: one of each kind
		static std::string sOne[2];
		sOne[0] = pDrop->szPrefix ? pDrop->szPrefix : "";
		sOne[1] = pDrop->szSuffix ? pDrop->szSuffix : "";
		for (std::string &t : sOne)
			t = t.substr(0, t.find('\t'));
		pDrop->szPrefix = sOne[0].empty() ? NULL : sOne[0].c_str();
		pDrop->szSuffix = sOne[1].empty() ? NULL : sOne[1].c_str();
	}
	return 1;
}

/* an item for a shop on Diablo II's strength (darkening_stores.cpp): Diablo's base idx, or the nClass-th kind of class item
 * (-1 for none), at item level nLevel in the tier that reaches, of the quality nQuality (IBLIS_QUALITY_...: rolled again until
 * it is, the last roll kept). 0 when the pack has no such base (a spellbook). The texts are read before the next call. */
extern "C" int DarkeningStockItem(IblisMonsterDrop *pDrop, int idx, int nClass, int nLevel, int nDlvl, int nDifficulty, int nQuality)
{
	if (nClass >= 0 && nClass < (int)Strength().aClass.size())
		for (idx = 0; AllItemsList[idx].iLoc != ILOC_INVALID && !(AllItemsList[idx].itype == ITYPE_LARMOR && StrengthBase(idx, 0)); idx++)
			;
	else
		nClass = -1;
	if (idx < 0 || AllItemsList[idx].iLoc == ILOC_INVALID || AllItemsList[idx].itype == ITYPE_GOLD || !StrengthBase(idx, 0))
		return 0;
	gnStockClass = nClass;
	for (int nTry = 0; nTry < 400; nTry++) {
		memset(pDrop, 0, sizeof(*pDrop));
		pDrop->nSize = sizeof(*pDrop);
		pDrop->szMonster = "darkening:shop";
		pDrop->nLevel = nLevel;
		pDrop->nDifficulty = nDifficulty;
		StrengthDrop(pDrop, idx, nQuality == IBLIS_QUALITY_UNIQUE ? 100 : -1, nQuality != IBLIS_QUALITY_NORMAL, nDlvl);
		if (pDrop->nQuality == nQuality)
			break;
	}
	gnStockClass = -2;
	return pDrop->szItem != NULL;
}

/* the bases Wirt gambles with: Diablo's weapons, armour, rings and amulets as a base of item level nLevel may be */
extern "C" int DarkeningGambleBase(int nLevel, int nType)
{
	std::vector<int> l;
	for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++) {
		const ItemDataStruct &t = AllItemsList[i];
		if (t.iRnd == IDROP_NEVER || t.itype == ITYPE_MISC || t.itype == ITYPE_FOOD || t.itype == ITYPE_GOLD || t.iMiscId == IMISC_UNIQUE
		    || !StrengthBase(i, 0) || StrengthBase(i, 0) > nLevel || (nType >= 0 ? t.itype != nType : t.itype == ITYPE_RING || t.itype == ITYPE_AMULET))
			continue;
		l.push_back(i);
	}
	return l.empty() ? -1 : l[random_(24, (int)l.size())];
}

/* a free place for an errand's thing on a level (errands.h), nArea squares each way, another for each nSalt */
extern "C" __declspec(dllexport) int DarkeningErrandSpot(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nArea, int nSalt, int *pnX, int *pnY)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return 0;
#ifdef HELLFIRE
	if (itParam->second.compare(0, 7, "diablo:") == 0) {
		typedef int (*SpotFn)(int, unsigned int, int, int, int, int *, int *);
		HMODULE hDiablo = LoadDiablo() ? GetModuleHandleA("darkening_diablo.dll") : NULL;
		SpotFn pfn = hDiablo ? (SpotFn)GetProcAddress(hDiablo, "DarkeningErrandSpot") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nArea, nSalt, pnX, pnY) : 0;
	}
#endif
	if (!LoadAiLevel(nLevelId, nGameSeed, nDifficulty))
		return 0;
	SetRndSeed(nGameSeed ^ (unsigned int)(nLevelId * 7919) ^ (unsigned int)nSalt * 2654435761u);
	for (int nTries = 1; nTries < 20000; nTries++) {
		const int x = random_(0, MAXDUNX), y = random_(0, MAXDUNY);
		bool bFree = true;
		for (int i = 0; i < nArea && bFree; i++)
			for (int j = 0; j < nArea && bFree; j++)
				bFree = x + i < MAXDUNX && y + j < MAXDUNY && FloorItemPlace(x + i, y + j);
		if (bFree) {
			*pnX = x + nArea / 2;
			*pnY = y + nArea / 2;
			return 1;
		}
	}
	return 0;
}
/* the errands' monsters. Diablo's sixteen levels are darkening_diablo.dll's, whose table of uniques has none of Hellfire's: it answers */
#ifdef HELLFIRE
#define ASK_DIABLO(type, name, args) \
	{ \
		typedef type; \
		HMODULE hDiablo = LoadDiablo() ? GetModuleHandleA("darkening_diablo.dll") : NULL;   /* a game in town has made none of its levels yet */ \
		AskFn pfn = hDiablo ? (AskFn)GetProcAddress(hDiablo, name) : NULL; \
		if (pfn) \
			return pfn args; \
		return 0; \
	}
#endif
/* a game begins: no bounties (u < 0), or one more */
extern "C" __declspec(dllexport) int DarkeningBountySet(unsigned int nGameSeed, int nDifficulty, int u)
{
#ifdef HELLFIRE
	ASK_DIABLO(int (*AskFn)(unsigned int, int, int), "DarkeningBountySet", (nGameSeed, nDifficulty, u))
#else
	const unsigned long long nKey = ((unsigned long long)(unsigned)nDifficulty << 32) | nGameSeed;
	if (u < 0)
		Bounties().erase(nKey);
	else if (u > UMT_BUTCHER && u < 200)
		Bounties()[nKey].insert(u);
	return 1;
#endif
}
/* the uniques of its own that a game has on a dungeon level, Diablo's quests' left out: how many */
extern "C" __declspec(dllexport) int DarkeningBountyPlanned(int nDungeonLevel, unsigned int nGameSeed, int nDifficulty, int *anUniques, int nMax)
{
#ifdef HELLFIRE
	ASK_DIABLO(int (*AskFn)(int, unsigned int, int, int *, int), "DarkeningBountyPlanned", (nDungeonLevel, nGameSeed, nDifficulty, anUniques, nMax))
#else
	int n = 0;
	try {
		int nAfterMonsters, nBeforeThemes;
		MakeLevel(nDungeonLevel, nGameSeed, nDifficulty, &nAfterMonsters, &nBeforeThemes);
	} catch (const Fatal &) {
		return 0;
	}
	for (int a = 0; a < nummonsters && n < nMax; a++) {
		const int u = monster[monstactive[a]]._uniqtype - 1;
		if (u > UMT_BUTCHER && UniqMonst[u].mlevel == nDungeonLevel && MonsterRow(-1, UniqMonst[u].mName))
			anUniques[n++] = u;
	}
	return n;
#endif
}
/* the demon of the sick villager's house (this library's own, as the house is): one of the uniques about as deep as the player has been, for a roll; set for a
 * game (u < 0: none); its monstats row */
extern "C" int DarkeningHousePick(int nDeepest, unsigned int nRoll)
{
	const int nLast = nDeepest > 15 ? 15 : nDeepest < 3 ? 3 : nDeepest;
	std::vector<int> aFit;
	for (int u = UMT_BUTCHER + 1; UniqMonst[u].mtype != -1; u++)
		if (UniqMonst[u].mlevel <= nLast && UniqMonst[u].mlevel > nLast - 4 && monsterdata[UniqMonst[u].mtype].mMonstClass == MC_DEMON && MonsterRow(-1, UniqMonst[u].mName))
			aFit.push_back(u);
	return aFit.empty() ? -1 : aFit[nRoll % aFit.size()];
}
extern "C" void DarkeningHouseSet(unsigned int nGameSeed, int nDifficulty, int u)
{
	const unsigned long long nKey = ((unsigned long long)(unsigned)nDifficulty << 32) | nGameSeed;
	if (u < 0)
		Houses().erase(nKey);
	else
		Houses()[nKey] = u;
}
extern "C" const char *DarkeningHouseRow(int u)
{
	return u > UMT_BUTCHER && u < 200 ? MonsterRow(-1, UniqMonst[u].mName) : 0;
}
/* a unique's monstats row, its name and the dungeon level it keeps to */
extern "C" __declspec(dllexport) const char *DarkeningBountyRow(int u, const char **pszName, int *pnLevel)
{
#ifdef HELLFIRE
	ASK_DIABLO(const char *(*AskFn)(int, const char **, int *), "DarkeningBountyRow", (u, pszName, pnLevel))
#else
	for (int i = 0; UniqMonst[i].mtype != -1; i++)
		if (i == u) {
			*pszName = UniqMonst[i].mName;
			*pnLevel = UniqMonst[i].mlevel;
			return MonsterRow(-1, UniqMonst[i].mName);
		}
	return NULL;
#endif
}
/* a monster's type by its row, and whether Diablo may put a type on a dungeon level (GetLevelMTypes) */
extern "C" int DarkeningMonsterTypeOf(const char *szMonster)
{
	int nUnique;
	return MonsterOfRow(szMonster, &nUnique);
}
extern "C" int DarkeningTypeAt(int nType, int nDungeonLevel)
{
	return nType >= 0 && nType < MT_GOLEM && (MonstAvailTbl[nType] & 3) && nDungeonLevel >= 15 * monsterdata[nType].mMinDLvl / 30 + 1
	    && nDungeonLevel <= 15 * monsterdata[nType].mMaxDLvl / 30 + 1;
}
/* the townspeople's errands (errands.h): whether a base is one that drops, Diablo's quest items and uniques' own bases left out */
extern "C" int DarkeningBaseDrops(const char *szCode)
{
	for (int i = 0; szCode && AllItemsList[i].iLoc != ILOC_INVALID; i++) {
		const char *c = ItemCode(i);
		if (c && !_stricmp(c, szCode) && AllItemsList[i].iRnd != IDROP_NEVER && AllItemsList[i].iMiscId != IMISC_UNIQUE && StrengthBase(i, 0))
			return 1;
	}
	return 0;
}
/* the level of the things about a player: the monsters' where he has been, but not far over his own */
extern "C" int DarkeningAreaLevel(int nDlvl, int nDifficulty, int nPlayerLevel)
{
	const int nLevel = StrengthArea(nDlvl > 16 ? 16 : nDlvl < 1 ? 1 : nDlvl, nDifficulty);
	return nLevel > nPlayerLevel + 3 ? nPlayerLevel + 3 : nLevel;
}
/* a weapon or an armour of a quality, as Wirt's gamble makes one */
extern "C" int DarkeningErrandItem(IblisMonsterDrop *pDrop, int nLevel, int nDlvl, int nDifficulty, int nQuality, unsigned int nSeed)
{
	SetRndSeed((int)nSeed);
	nLevel = nLevel < 12 ? 12 : nLevel > 99 ? 99 : nLevel;
	for (int nTry = 0; nTry < 20; nTry++)
		if (DarkeningStockItem(pDrop, DarkeningGambleBase(nLevel, -1), -1, nLevel, nDlvl, nDifficulty, nQuality) && pDrop->nQuality == nQuality)
			return 1;
	return 0;
}

static int SetupDrop(IblisMonsterDrop *pDrop, int idx, int lvl, int uper, BOOL bGood, int nDlvl)
{
	const ItemDataStruct &tItem = AllItemsList[idx];
	if (Strength().bOn && tItem.itype != ITYPE_GOLD)
		return StrengthDrop(pDrop, idx, uper, bGood, nDlvl);
	if (tItem.itype == ITYPE_GOLD) {   /* GetItemAttrs: gold by the dungeon level (Hellfire's items_get_currlevel) */
		int nItemLvl = nDlvl;
		if (nDlvl >= 17 && nDlvl <= 20)
			nItemLvl = nDlvl - 8;
		if (nDlvl >= 21 && nDlvl <= 24)
			nItemLvl = nDlvl - 7;
		const int nAdd = pDrop->nDifficulty == 1 ? 16 : pDrop->nDifficulty == 2 ? 32 : 0;
		int rndv = 5 * (nItemLvl + nAdd) + random_(21, 10 * (nItemLvl + nAdd));
		if (InitLevelType(nDlvl) == DTYPE_HELL)
			rndv += rndv >> 3;
		if (rndv > GOLD_MAX_LIMIT)
			rndv = GOLD_MAX_LIMIT;
		pDrop->nGold = rndv;
		return 1;
	}
	pDrop->szItem = ItemCode(idx);
	if (!pDrop->szItem)
		return 1;   // a base the Darkening has no row for: nothing
	pDrop->nItemLevel = lvl;
	pDrop->nQuality = IBLIS_QUALITY_NORMAL;
	if (tItem.iMiscId == IMISC_UNIQUE)
		return 1;
	if (tItem.iMiscId == IMISC_BOOK) {   /* GetItemAttrs' GetBookSpell, from half the level: the book's spell */
		int bl = lvl >> 1;
		if (bl == 0)
			bl = 1;
		int rv = random_(14, MAX_SPELLS) + 1, s = SPL_FIREBOLT, bs = SPL_FIREBOLT;
		while (rv > 0) {
			if (spelldata[s].sBookLvl != -1 && bl >= spelldata[s].sBookLvl) {
				rv--;
				bs = s;
			}
			s++;
			if (s == SPL_RESURRECT)
				s++;
			if (s == SPL_HEALOTHER)
				s++;
			if (s == MAX_SPELLS)
				s = 1;
		}
		/* the Darkening's books are magic, their suffix the spell (tools/engine_pack.py book_suffixes) */
		static char szBook[64];
		snprintf(szBook, sizeof(szBook), "darkening:book:%s", strcmp(spelldata[bs].sNameText, "Search") == 0 ? "Search Spell"
		                                                                                                    : spelldata[bs].sNameText);
		pDrop->szSuffix = DarkeningAffixByName(FALSE, szBook);   // NULL: no book of that spell in 1.0's tables
		pDrop->nQuality = pDrop->szSuffix ? IBLIS_QUALITY_MAGIC : IBLIS_QUALITY_NORMAL;
		return 1;
	}
	/* SetupAllItems */
	int iblvl = -1;
	if (random_(32, 100) <= 10 || random_(33, 100) <= lvl)
		iblvl = lvl;
	if (tItem.iMiscId == IMISC_STAFF || tItem.iMiscId == IMISC_RING || tItem.iMiscId == IMISC_AMULET || bGood)
		iblvl = lvl;
	if (uper == 15)
		iblvl = lvl + 4;
	if (iblvl == -1)
		return 1;
	/* CheckUnique */
	if (random_(28, 100) <= uper) {
		/* single player's UniqueItemFlag: a unique already made for the player is left out (Devilution's
		 * "recreate || !UniqueItemFlag[j] || gbMaxPlayers != 1"), and the one chosen is marked */
		int numu = 0, last = -1;
		for (int j = 0; UniqueItemList[j].UIItemId != UITYPE_INVALID; j++)
			if (UniqueItemList[j].UIItemId == tItem.iItemId && iblvl >= UniqueItemList[j].UIMinLvl
			    && !(gnDropPlayer && DarkeningUniqueTaken(gnDropPlayer, pDrop->nDifficulty, j, 0))) {
				numu++;
				last = j;
			}
		if (numu) {
			random_(29, 10);
			pDrop->nQuality = IBLIS_QUALITY_UNIQUE;
			pDrop->szUnique = DarkeningUniqueRow(UniqueItemList[last].UIName);
			if (gnDropPlayer)
				DarkeningUniqueTaken(gnDropPlayer, pDrop->nDifficulty, last, 1);
			return 1;
		}
	}
	/* GetItemBonus */
	int nlist[256];
	int nPlt = 0;
	switch (tItem.itype) {
	case ITYPE_SWORD: case ITYPE_AXE: case ITYPE_MACE: nPlt = PLT_WEAP; break;
	case ITYPE_BOW: nPlt = PLT_BOW; break;
	case ITYPE_SHIELD: nPlt = PLT_SHLD; break;
	case ITYPE_LARMOR: case ITYPE_HELM: case ITYPE_MARMOR: case ITYPE_HARMOR: nPlt = PLT_ARMO; break;
	case ITYPE_RING: case ITYPE_AMULET: nPlt = PLT_MISC; break;
	case ITYPE_STAFF: {   /* GetStaffSpell (Hellfire: always a spell) and GetStaffPower */
#ifndef HELLFIRE
		if (random_(17, 4) == 0) {
			if (DropPower(PLT_STAFF, iblvl >> 1, iblvl, bGood, &pDrop->szPrefix, &pDrop->szSuffix))
				pDrop->nQuality = IBLIS_QUALITY_MAGIC;
			return 1;
		}
#endif
		int l = iblvl >> 1;
		if (l == 0)
			l = 1;
		int rv = random_(18, MAX_SPELLS) + 1, s = SPL_FIREBOLT, bs = SPL_FIREBOLT;
		while (rv > 0) {
			if (spelldata[s].sStaffLvl != -1 && l >= spelldata[s].sStaffLvl) {
				rv--;
				bs = s;
			}
			s++;
			if (s == SPL_RESURRECT)
				s++;
			if (s == SPL_HEALOTHER)
				s++;
			if (s == MAX_SPELLS)
				s = SPL_FIREBOLT;
		}
		const int minc = spelldata[bs].sStaffMin;
		const int maxc = spelldata[bs].sStaffMax - minc + 1;
		static char szSkill[64];   // the drop is read before the next one is asked
		snprintf(szSkill, sizeof(szSkill), "darkening:%s", spelldata[bs].sNameText);
		pDrop->szChargedSkill = szSkill;
		pDrop->nChargedLevel = 1;   // Diablo II's charges need one; the Diablo classes cast it at their own level (Iblis-Engine 0325)
		pDrop->nCharges = minc + random_(19, maxc);
		pDrop->nQuality = IBLIS_QUALITY_NORMAL;   /* white, as Diablo's: only GetStaffPower's prefix makes it magic */
		if (random_(15, 10) == 0 || bGood) {   /* GetStaffPower: a prefix now and then */
			int nl = 0;
			for (int j = 0; PL_Prefix[j].PLPower != IPL_INVALID && nl < 255; j++)
				if ((PL_Prefix[j].PLIType & PLT_STAFF) && PL_Prefix[j].PLMinLvl <= iblvl && (!bGood || PL_Prefix[j].PLOk)) {
					nlist[nl++] = j;
					if (PL_Prefix[j].PLDouble && nl < 256)
						nlist[nl++] = j;
				}
			if (nl != 0) {
				const int pi = nlist[random_(16, nl)];
				pDrop->szPrefix = DarkeningAffixKey(TRUE, pi);
				if (pDrop->szPrefix)
					pDrop->nQuality = IBLIS_QUALITY_MAGIC;
				if (PL_Prefix[pi].PLPower == IPL_CHARGES)   /* Plentiful, Bountiful (SaveItemPower): the charges times 2 or 3 */
					pDrop->nCharges *= PL_Prefix[pi].PLParam1;
			}
		}
		return 1;
	}
	}
	if (nPlt && DropPower(nPlt, (iblvl >> 1) > 25 ? 25 : (iblvl >> 1), iblvl, bGood, &pDrop->szPrefix, &pDrop->szSuffix))
		pDrop->nQuality = IBLIS_QUALITY_MAGIC;
	return 1;
}

/* ---- the objects used (object.operate; Iblis-Engine engine/patches/0102; docs/AUDIT.md 2.1, step 4) ----
 *
 * What a Darkening object does when a player uses it is Diablo's own (objects.cpp): the level's objects are made
 * again, once per level and game, as darkening.monsters placed them (each with the seed and contents Diablo rolled for
 * it: AddBarrel, AddChest, AddSarc), and the one at the square used runs Diablo's code from its own seed:
 *   BreakBarrel     a barrel breaks at the first blow (its _oVar1 is 0): on _oVar2 <= 1 a useful item (_oVar3 0) or
 *                   any item, on _oVar2 >= 8 the skeleton PreSpawnSkeleton kept for it (an exploding barrel's fire waits)
 *   OperateChest    _oVar1 items: any item where _oVar2 isn't 0, else a useful one (a trapped chest's missile waits)
 *   OperateSarc     on _oVar1 <= 2 an item, on _oVar1 >= 8 its skeleton
 * Items are CreateRndItem's (RndAllItems, or RndUItem for onlygood, then SetupAllItems at twice the dungeon level,
 * Hellfire's items_get_currlevel) and CreateRndUseful's (SetupAllUseful at the dungeon level), each from a seed drawn
 * as Diablo draws it. The object then plays its operating frames and can't be used again. */
struct UsedObject {
	ObjectStruct tObject;
	const char *szSkeleton;   // the monstats row of the skeleton it keeps, or null
	bool bUsed;
};
struct UsedLevel {
	std::vector<UsedObject> aObjects;
	std::vector<int> aPieces;   // dPiece as the level's doors and levers leave it
	std::vector<BYTE> aSol;     // the tileset's SOL, by piece
	std::vector<BYTE> aDungeon, aPreDungeon;   // dungeon and pdungeon, the megatiles a lever's ObjChangeMap reads
	int nSetX, nSetY;   // setpc_x, setpc_y: the level's quest piece (a book's drop counts from it)
	int nMonsters;      // the monsters InitMonsters placed (nummonsters less the players' golems' places)
	int nLevelId;       // the place and the game it is of (NoteTrap)
	unsigned int nGameSeed;
};
static std::map<unsigned long long, UsedLevel> &LevelObjects()
{
	static std::map<unsigned long long, UsedLevel> aLevels;
	return aLevels;
}

static int ItemLevel(int nDlvl)   // Hellfire's items_get_currlevel
{
#ifdef HELLFIRE
	if (nDlvl >= 17 && nDlvl <= 20)
		return nDlvl - 8;
	if (nDlvl >= 21 && nDlvl <= 24)
		return nDlvl - 7;
#endif
	return nDlvl;
}

static void DropAtObject(const IblisMonsterDrop &tDrop, int idx);

/* CreateRndItem: the base from the object's seed, the item from the next */
static void ObjectItem(int nDlvl, int nDifficulty, BOOL bOnlyGood)
{
	const int curlv = ItemLevel(nDlvl);
	int ril[512], ri = 0, idx;
	if (bOnlyGood) {   /* RndUItem(-1) */
		for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++) {
			BOOL ok = AllItemsList[i].iRnd != IDROP_NEVER && 2 * curlv >= AllItemsList[i].iMinMLvl;
			if (AllItemsList[i].itype == ITYPE_MISC || AllItemsList[i].itype == ITYPE_GOLD || AllItemsList[i].itype == ITYPE_FOOD)
				ok = FALSE;
			if (AllItemsList[i].iMiscId == IMISC_BOOK)
				ok = TRUE;
			if (AllItemsList[i].iSpell == SPL_RESURRECT || AllItemsList[i].iSpell == SPL_HEALOTHER)
				ok = FALSE;
			if (ok && ri < 512)
				ril[ri++] = i;
		}
		idx = ril[random_(25, ri)];
	} else if (random_(26, 100) > 25) {   /* RndAllItems */
		idx = IDI_GOLD;
	} else {
		for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++) {
			if (AllItemsList[i].iRnd != IDROP_NEVER && 2 * curlv >= AllItemsList[i].iMinMLvl && ri < 512)
				ril[ri++] = i;
			if (AllItemsList[i].iSpell == SPL_RESURRECT || AllItemsList[i].iSpell == SPL_HEALOTHER)
				ri--;   // Diablo's single-player bug, kept
		}
		if (ri <= 0)
			return;
		idx = ril[random_(26, ri)];
	}
	SetRndSeed(GetRndSeed());   // SetupAllItems' seed: Diablo's next item goes on from here
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = nDifficulty;
	SetupDrop(&tDrop, idx, 2 * curlv, 1, bOnlyGood, nDlvl);
	DropAtObject(tDrop, idx);
}

/* the drop to the engine, and to -modlog */
static void DropAtObject(const IblisMonsterDrop &tDrop, int idx)
{
	if (tDrop.nGold <= 0 && !tDrop.szItem)
		return;
	char szLine[240];
	snprintf(szLine, sizeof(szLine), "  drops %d gold, item %s (Diablo's %d, %s), level %d, quality %d, %s %s %s", tDrop.nGold,
	    tDrop.szItem ? tDrop.szItem : "-", idx, idx >= 0 ? AllItemsList[idx].iName : "-", tDrop.nItemLevel, tDrop.nQuality,
	    tDrop.szPrefix ? tDrop.szPrefix : "", tDrop.szSuffix ? tDrop.szSuffix : "", tDrop.szUnique ? tDrop.szUnique : "");
	gpEngine->Log(szLine);
	gpEngine->ObjectDrop(&tDrop);
}

/* CreateTypeItem: a base of the type (RndTypeItems), the item from the next seed */
static void ObjectTypeItem(int nDlvl, int nDifficulty, BOOL bOnlyGood, int nItemType, int nMisc)
{
	const int curlv = ItemLevel(nDlvl);
	int idx = IDI_GOLD;
	if (nItemType != ITYPE_GOLD) {
		int ril[512], ri = 0;
		for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
			if (AllItemsList[i].iRnd != IDROP_NEVER && curlv << 1 >= AllItemsList[i].iMinMLvl && AllItemsList[i].itype == nItemType
			    && (nMisc == -1 || AllItemsList[i].iMiscId == nMisc) && ri < 512)
				ril[ri++] = i;
		if (ri <= 0)
			return;
		idx = ril[random_(27, ri)];
	}
	SetRndSeed(GetRndSeed());
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = nDifficulty;
	SetupDrop(&tDrop, idx, 2 * curlv, 1, bOnlyGood, nDlvl);
	DropAtObject(tDrop, idx);
}

/* CreateTypeItem for a quest (M_DoTalk's Zhar: a book beside him), from nSeed: the drop, for the quest's QuestDrop */
extern "C" __declspec(dllexport) int DarkeningTypeItemFor(IblisMonsterDrop *pDrop, int nDlvl, unsigned int nSeed, BOOL bOnlyGood, int nItemType, int nMisc)
{
	const int curlv = ItemLevel(nDlvl);
	int ril[512], ri = 0;
	for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
		if (AllItemsList[i].iRnd != IDROP_NEVER && curlv << 1 >= AllItemsList[i].iMinMLvl && AllItemsList[i].itype == nItemType
		    && (nMisc == -1 || AllItemsList[i].iMiscId == nMisc) && ri < 512)
			ril[ri++] = i;
	if (ri <= 0)
		return 0;
	SetRndSeed(nSeed);
	const int idx = ril[random_(27, ri)];
	SetRndSeed(GetRndSeed());
	return SetupDrop(pDrop, idx, 2 * curlv, 1, bOnlyGood, nDlvl);
}

/* SpawnLoot's Na-Krul (Hellfire monster.cpp): CreateMagicWeapon's great sword, war staff and long war bow, magic or
 * unique (SetupAllItems with onlygood) of twice the Crypt's item level (items_get_currlevel on level 24: 17), and
 * CreateSpellBook's book of Apocalypse (its level sBookLvl + 1, as a Darkening book its spell's suffix). Hellfire draws
 * the weapon's base by its type and rolls until the picture is the one asked for; here the base is the one with that
 * picture. Returns how many were made (up to nMax). */
extern "C" __declspec(dllexport) int DarkeningNakrulLoot(IblisMonsterDrop *aDrops, int nMax, unsigned int nSeed, int nDifficulty)
{
#ifdef HELLFIRE
	static const int kWeapons[3][2] = { { ITYPE_SWORD, ICURS_GREAT_SWORD }, { ITYPE_STAFF, ICURS_WAR_STAFF }, { ITYPE_BOW, ICURS_LONG_WAR_BOW } };
	const int curlv = 17;
	gbMaxPlayers = 1;
	int n = 0;
	for (int k = 0; k < 3 && n < nMax; k++) {
		int idx = -1;
		for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
			if (AllItemsList[i].itype == kWeapons[k][0] && AllItemsList[i].iCurs == kWeapons[k][1]) {
				idx = i;
				break;
			}
		if (idx < 0)
			continue;
		IblisMonsterDrop &d = aDrops[n];
		memset(&d, 0, sizeof(d));
		d.nSize = sizeof(d);
		d.nDifficulty = nDifficulty;
		SetRndSeed((int)(nSeed + 7919u * (unsigned)(k + 1)));
		SetRndSeed(GetRndSeed());
		if (SetupDrop(&d, idx, 2 * curlv, 1, TRUE, 24) && d.szItem)
			n++;
	}
	const int lvl = spelldata[SPL_APOCA].sBookLvl + 1;
	if (n < nMax && lvl >= 1) {
		int idx = -1;
		for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
			if (AllItemsList[i].iMiscId == IMISC_BOOK && AllItemsList[i].iRnd != IDROP_NEVER && 2 * lvl >= AllItemsList[i].iMinMLvl && ItemCode(i))
				idx = i;
		if (idx >= 0) {
			IblisMonsterDrop &d = aDrops[n];
			memset(&d, 0, sizeof(d));
			d.nSize = sizeof(d);
			d.nDifficulty = nDifficulty;
			d.szItem = ItemCode(idx);
			d.nItemLevel = 2 * lvl;
			d.szSuffix = DarkeningAffixByName(FALSE, "darkening:book:Apocalypse");
			d.nQuality = d.szSuffix ? IBLIS_QUALITY_MAGIC : IBLIS_QUALITY_NORMAL;
			n++;
		}
	}
	return n;
#else
	(void)aDrops;
	(void)nMax;
	(void)nSeed;
	(void)nDifficulty;
	return 0;
#endif
}

/* CreateRndUseful: SetupAllUseful from a drawn seed */
static void ObjectUseful(int nDlvl)
{
	const int lvl = ItemLevel(nDlvl);
	SetRndSeed(GetRndSeed());
	int idx;
#ifdef HELLFIRE
	switch (random_(34, 7)) {
	case 0: idx = lvl <= 1 ? IDI_HEAL : IDI_PORTAL; break;
	case 1: case 2: idx = IDI_HEAL; break;
	case 3: idx = lvl <= 1 ? IDI_MANA : IDI_PORTAL; break;
	case 4: case 5: idx = IDI_MANA; break;
	default: idx = IDI_OIL; break;
	}
#else
	idx = random_(34, 2) != 0 ? IDI_HEAL : IDI_MANA;
	if (lvl > 1 && random_(34, 3) == 0)
		idx = IDI_PORTAL;
#endif
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.szItem = ItemCode(idx);
	tDrop.nItemLevel = lvl;
	DropAtObject(tDrop, idx);
}

/* the level's objects, made again once per level and game */
static UsedLevel *ObjectsOf(int nLevelId, int nLevel, unsigned int nGameSeed, int nDifficulty)
{
	DunSizeOf(nLevel);
	const unsigned long long nKey = ((unsigned long long)(unsigned)nLevelId << 32) | nGameSeed;
	auto it = LevelObjects().find(nKey);
	if (it != LevelObjects().end())
		return &it->second;
	UsedLevel tLevel;
	std::vector<UsedObject> &aObjects = tLevel.aObjects;
	try {
		int nAfterMonsters, nBeforeThemes;
		MakeLevel(nLevel, nGameSeed, nDifficulty, &nAfterMonsters, &nBeforeThemes);
	} catch (const Fatal &tFatal) {
		char szLine[320];
		snprintf(szLine, sizeof(szLine), "darkening.objects, level %d: %s", nLevel, tFatal.szText);
		gpEngine->Log(szLine);
		return NULL;
	}
	for (int a = 0; a < nobjects; a++) {
		UsedObject tUsed = {};
		tUsed.tObject = object[objectactive[a]];
		const int ot = tUsed.tObject._otype;
		const int nSkeleton = ot == OBJ_SARC ? tUsed.tObject._oVar2 : (ot == OBJ_BARREL || ot == OBJ_BARRELEX) ? tUsed.tObject._oVar4 : -1;
		const bool bKeeps = ot == OBJ_SARC ? tUsed.tObject._oVar1 >= 8 : (ot == OBJ_BARREL || ot == OBJ_BARRELEX) && tUsed.tObject._oVar2 >= 8;
		if (bKeeps && nSkeleton >= 0 && nSkeleton < MAXMONSTERS && monster[nSkeleton].MType)
			tUsed.szSkeleton = MonsterRow(monster[nSkeleton].MType->mtype, monster[nSkeleton].MData->mName);
		aObjects.push_back(tUsed);
	}
	tLevel.aPieces.assign(&dPiece[0][0], &dPiece[0][0] + DUN_MOST * DUN_MOST);
	tLevel.aDungeon.assign(&dungeon[0][0], &dungeon[0][0] + DMAXX * DMAXY);
	tLevel.aPreDungeon.assign(&pdungeon[0][0], &pdungeon[0][0] + DMAXX * DMAXY);
	tLevel.nSetX = setpc_x;
	tLevel.nSetY = setpc_y;
	tLevel.nMonsters = nummonsters - MAX_PLRS;
	char szName[64];
	DWORD nSol = 0;
	BYTE *pSol = LoadFileInMem(TilesetFile(nLevel, "SOL", szName, sizeof(szName)), &nSol);
	if (pSol) {
		tLevel.aSol.assign(pSol, pSol + nSol);
		mem_free_dbg(pSol);
	}
	tLevel.nLevelId = nLevelId;
	tLevel.nGameSeed = nGameSeed;
	return &(LevelObjects()[nKey] = std::move(tLevel));
}

/* a door (OperateL1LDoor ... OperateL3RDoor), run on the level's squares as the doors left them: Diablo's code changes
 * the door's square and its neighbours' pieces (ObjSetMicro, DoorSet); each changed square goes to the engine with its
 * SOL, so its walls and collision follow. A door doesn't close on a player, monster or corpse, as in Diablo. */
/* ---- the shrines (objects.cpp OperateShrine; AUDIT 2.1 step 4) ----
 * The shrine's kind is the one Diablo's AddShrine rolled for it (_oVar1); each runs from the shrine's seed on the player
 * who used it, through the engine's User commands (Iblis-Engine 0111). Diablo's stats are Diablo II's base stats
 * (Magic is energy), its spells the Darkening's skills ("darkening:<spell>"), its items' durability, armor, damage and
 * charges their base stats. */
enum { STAT_D2_STR = 0, STAT_D2_ENERGY = 1, STAT_D2_DEX = 2, STAT_D2_VIT = 3, STAT_D2_MANA = 8, STAT_D2_MAXMANA = 9,
	STAT_D2_ARMOR = 31, STAT_D2_GOLD = 14, STAT_D2_LEVEL = 12, STAT_D2_EXP = 13, STAT_D2_MAXDAM = 22, STAT_D2_MAXDAM2 = 24, STAT_D2_DUR = 72, STAT_D2_MAXDUR = 73, STAT_D2_CHARGED = 204 };

/* a base code's Diablo item type, by Hellfire's list (item_rows.txt counts it); darkening_diablo.dll asks darkening.dll */
#ifdef HELLFIRE
extern "C" __declspec(dllexport) int DarkeningItemType(const char *szCode)
{
	for (int i = 0; szCode && AllItemsList[i].iLoc != ILOC_INVALID; i++)
		if (const char *sz = ItemCode(i))
			if (_stricmp(sz, szCode) == 0)
				return AllItemsList[i].itype;
	return -1;
}
#else
static int DarkeningItemType(const char *szCode)
{
	typedef int (*ItemTypeFn)(const char *);
	static ItemTypeFn pfn;
	if (!pfn) {
		HMODULE h = GetModuleHandleA("darkening.dll");
		pfn = h ? (ItemTypeFn)GetProcAddress(h, "DarkeningItemType") : NULL;
	}
	return pfn ? pfn(szCode) : -1;
}
#endif

static int SpellSkill(int nSpell)
{
	return gpEngine->SkillIdByName((std::string("darkening:") + spelldata[nSpell].sNameText).c_str());
}

/* Diablo's spell shrines' cost: a tenth of the most mana the player has without items (_pMaxManaBase) */
static void ShrineManaCost()
{
	const int nMaxBase = gpEngine->ItemUserStat(STAT_D2_MAXMANA) >> 8;
	const int t = nMaxBase / 10;
	if (t <= 0)
		return;
	int nMana = 0;
	gpEngine->ItemUserLife(NULL, NULL, &nMana, NULL);
	gpEngine->UserAddStat(STAT_D2_MAXMANA, -t);
	/* Diablo takes t from the mana too, but keeps what it had when that would leave none; the new most may already have
	 * cut it down */
	int nNow = 0;
	gpEngine->ItemUserLife(NULL, NULL, &nNow, NULL);
	const int nWant = nMana > t ? nMana - t : nMana;
	if (nWant < nNow)
		gpEngine->UserAddStat(STAT_D2_MANA, nWant - nNow);
}

/* a spell two levels up (at most Diablo's 15), learnt if it wasn't */
static void ShrineSpellUp(int nSpell, int nLevels)
{
	const int nSkill = SpellSkill(nSpell);
	if (nSkill < 0)
		return;
	int nLevel = gpEngine->ItemUserSkillLevel(nSkill);
	for (int k = 0; k < nLevels; k++)
		if (nLevel < MAX_SPELL_LEVEL)
			nLevel++;
	gpEngine->ItemUserSetSkill(nSkill, nLevel);
}

/* each of the player's items, with its Diablo type, for the item shrines */
struct ShrineItem {
	IblisUserItem t;
	int nType;
};
static std::vector<ShrineItem> ShrineItems()
{
	IblisUserItem aItems[256];
	const int n = gpEngine->UserItems(aItems, 256);
	std::vector<ShrineItem> a;
	for (int k = 0; k < n && k < 256; k++)
		a.push_back({ aItems[k], DarkeningItemType(aItems[k].szCode) });
	return a;
}
static int ItemStat(const ShrineItem &tItem, int nStat)
{
	gpEngine->UserTargetItem(tItem.t.nItemId);
	return gpEngine->SkillItemStat(nStat, 0);
}
static void ItemSetStat(const ShrineItem &tItem, int nStat, int nValue)
{
	gpEngine->UserTargetItem(tItem.t.nItemId);
	gpEngine->SkillSetItemStat(nStat, 0, nValue);
}
static bool IsWeapon(int nType)
{
	return nType == ITYPE_SWORD || nType == ITYPE_AXE || nType == ITYPE_BOW || nType == ITYPE_MACE || nType == ITYPE_STAFF;
}
static bool IsArmor(int nType)
{
	return nType == ITYPE_SHIELD || nType == ITYPE_HELM || nType == ITYPE_LARMOR || nType == ITYPE_MARMOR || nType == ITYPE_HARMOR;
}
/* _iMaxDam: as a bonus to the most damage, one hand's and two hands' (Diablo II keeps the most above the least) */
static void ItemMaxDamage(const ShrineItem &tItem, int nDelta)
{
	for (int nStat : { STAT_D2_MAXDAM, STAT_D2_MAXDAM2 })
		ItemSetStat(tItem, nStat, ItemStat(tItem, nStat) + nDelta);
}

/* a shrine's use: 1 when its kind is ported (the others wait, AUDIT 2.1) */
/* OperateShrine's InitDiabloMsg: the shrine's message (Diablo's MsgStrings, the Darkening's strings darkening:msg:<n>)
 * over the player's head (Iblis-Engine 0329; Diablo shows it in the middle of the screen). Single player's: Spooky's
 * and Tainted's own words to the one who used it; Solar's by the hour, as Hellfire's (the computer's clock). */
static void ShrineMessage(int nShrine)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, UserMessage) + sizeof(void *)) || !gpEngine->UserMessage)
		return;
	int nMsg = -1;
	if (nShrine >= SHRINE_MYSTERIOUS && nShrine <= SHRINE_CRYPTIC)
		nMsg = EMSG_SHRINE_MYSTERIOUS + nShrine;
	else if (nShrine == SHRINE_MAGICAL2)
		nMsg = EMSG_SHRINE_MAGICAL;
	else if (nShrine >= SHRINE_ELDRITCH && nShrine <= SHRINE_SPIRITUAL)
		nMsg = EMSG_SHRINE_ELDRITCH + nShrine - SHRINE_ELDRITCH;
	else if (nShrine == SHRINE_SPOOKY)
		nMsg = EMSG_SHRINE_SPOOKY1;
	else if (nShrine >= SHRINE_ABANDONED && nShrine <= SHRINE_GLIMMERING)
		nMsg = EMSG_SHRINE_ABANDONED + nShrine - SHRINE_ABANDONED;
	else if (nShrine == SHRINE_TAINTED)
		nMsg = EMSG_SHRINE_TAINTED1;
#ifdef HELLFIRE
	else if (nShrine >= SHRINE_OILY && nShrine <= SHRINE_SHIMMERING)
		nMsg = EMSG_SHRINE_OILY + nShrine - SHRINE_OILY;
	else if (nShrine == SHRINE_SOLAR) {
		time_t tNow = time(NULL);
		const int nHour = localtime(&tNow)->tm_hour;
		nMsg = nHour > 20 || nHour < 4 ? EMSG_SHRINE_SOLAR4 : nHour > 18 ? EMSG_SHRINE_SOLAR3 : nHour > 12 ? EMSG_SHRINE_SOLAR2
		    : nHour > 4 ? EMSG_SHRINE_SOLAR1 : -1;
	} else if (nShrine == SHRINE_MURPHYS)
		nMsg = EMSG_SHRINE_MURPHYS;
#endif
	if (nMsg < 0)
		return;
	char szKey[32];
	snprintf(szKey, sizeof(szKey), "darkening:msg:%d", nMsg);
	gpEngine->UserMessage(szKey);
}

/* the Secluded shrine's map (OperateShrine: every automapview square seen), from the server's thread to the automap's on
 * the client's: the levels whose whole map is to show, taken by Automap the next time it runs for one. In one process
 * (a game of one's own) the player who used it sees it; a player of another process in the game would not, nor would
 * Diablo show it to anyone else. */
struct RevealLevels {   /* kept inside a function: this library's globals aren't constructed (as AutomapLevels) */
	std::mutex tLock;
	std::set<int> aLevels;
};
static RevealLevels &Reveal()
{
	static RevealLevels t;
	return t;
}
/* Hidden Paths (darkening_monk.cpp PathsLight): what its missiles show, from the client's missiles to its automap (both on the client's thread, but the lock is
 * there already): a circle about a point, in sub-tiles, for the map of the player whose missile it is. The last 64 are kept: in a place without this map no one
 * takes them */
struct RevealCircle { unsigned int nOwnerId; int nX, nY, nSquares; };
static std::vector<RevealCircle> &RevealCircles()
{
	static std::vector<RevealCircle> t;
	return t;
}
void RevealAround(unsigned int nOwnerId, int nX, int nY, int nSquares)
{
	std::lock_guard<std::mutex> tGuard(Reveal().tLock);
	if (RevealCircles().size() >= 64)
		RevealCircles().erase(RevealCircles().begin());
	RevealCircles().push_back({ nOwnerId, nX, nY, nSquares });
}
static int gnShrineLevelId;   /* the level of the shrine being used (UseObject) */
static const char *gszShrineClass = "";   /* and its user's playerclass.txt code */
static int gnShrineX, gnShrineY;   /* and its square */
/* darkening.dll draws every level's map, darkening_diablo.dll runs Diablo's levels' objects: a request goes to
 * darkening.dll's list */
extern "C" __declspec(dllexport) void DarkeningRevealLevel(int nLevelId)
{
	std::lock_guard<std::mutex> tGuard(Reveal().tLock);
	Reveal().aLevels.insert(nLevelId);
}
static void RevealLevel(int nLevelId)
{
#ifndef HELLFIRE
	typedef void (*RevealFn)(int);
	static RevealFn pfnReveal;
	if (!pfnReveal) {
		HMODULE hDarkening = GetModuleHandleA("darkening.dll");
		pfnReveal = hDarkening ? (RevealFn)GetProcAddress(hDarkening, "DarkeningRevealLevel") : NULL;
	}
	if (pfnReveal) {
		pfnReveal(nLevelId);
		return;
	}
#endif
	DarkeningRevealLevel(nLevelId);
}

#ifdef HELLFIRE
/* Hellfire's shrines' experience (Iblis-Engine 0333) */
static void UserExperience(int nDelta)
{
	if (nDelta && gpEngine->nSize >= (int)(offsetof(IblisEngine, UserExperience) + sizeof(void *)) && gpEngine->UserExperience)
		gpEngine->UserExperience(nDelta);
}
/* a shrine's missile "from player 0" at the players: Iblis-Engine 0330's trap at the shrine's square (or the player's,
 * -1), cast at the player's character level and no spell level (SpellDamage takes a trap's as spell level 0) */
static void ShrineMissile(const char *szSkill, int nSquareX, int nSquareY)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, ObjectTrap) + sizeof(void *)) || !gpEngine->ObjectTrap)
		return;
	if (nSquareX < 0) {   /* the player's square: no API gives it here, so the shrine's, whose missile reaches him */
		nSquareX = gnShrineX;
		nSquareY = gnShrineY;
	}
	gpEngine->ObjectTrap(szSkill, 1, gpEngine->ItemUserStat(STAT_D2_LEVEL), nSquareX, nSquareY, 100);
}
#endif

static int UseShrine(ObjectStruct &o, int nLevel, int nDifficulty, const std::vector<int> &aPieces, std::vector<UsedObject> &aObjects)
{
	SetRndSeed(o._oRndSeed);
	const int nLevelType = InitLevelType(nLevel);
	switch (o._oVar1) {
	case SHRINE_MAGICAL:
	case SHRINE_MAGICAL2: {   /* Mana Shield cast on the player, at twice the level type's number */
		const int nSkill = SpellSkill(SPL_MANASHIELD);
		if (nSkill >= 0)
			gpEngine->UserCastSkill(nSkill, 2 * nLevelType);
		return 1;
	}
	case SHRINE_CRYPTIC: {   /* a Nova from the player, and full mana */
		const int nSkill = SpellSkill(SPL_NOVA);
		if (nSkill >= 0)
			gpEngine->UserCastSkill(nSkill, 2 * nLevelType);
		int nMaxMana = 0;
		gpEngine->ItemUserLife(NULL, NULL, NULL, &nMaxMana);
		gpEngine->ItemUserHeal(0, nMaxMana);
		return 1;
	}
	case SHRINE_HOLY: {   /* the player phased to a random square: not solid, no object, no monster */
		std::vector<bool> aObject(MAXDUNX * MAXDUNY, false);
		for (const UsedObject &t : aObjects)
			if (t.tObject._ox >= 0 && t.tObject._oy >= 0 && t.tObject._ox < MAXDUNX && t.tObject._oy < MAXDUNY)
				aObject[t.tObject._ox * MAXDUNY + t.tObject._oy] = true;
		int xx, yy, j = 0;
		do {
			xx = random_(159, MAXDUNX);
			yy = random_(159, MAXDUNY);
			j++;
			if (j > MAXDUNX * MAXDUNY)
				return 1;
		} while (nSolidTable[aPieces[xx * DUN_MOST + yy]] || aObject[xx * MAXDUNY + yy] || gpEngine->ObjectSquareTaken(xx, yy));
		gpEngine->UserTeleport(xx, yy);
		return 1;
	}
	case SHRINE_SPIRITUAL: {   /* gold for each empty cell of the inventory (Diablo's 10 x 4 grid), to the player's gold */
		int nUsed = 0;
		for (const ShrineItem &t : ShrineItems())
			if (t.t.nPlace == 1)
				nUsed += t.t.nWidth * t.t.nHeight;
		int nGold = 0;
		for (int j = nUsed; j < NUM_INV_GRID_ELEM; j++) {
			nGold += 5 * nLevelType + random_(160, 10 * nLevelType);
			GetRndSeed();   // the pile's seed
		}
		gpEngine->UserGold(nGold);
		return 1;
	}
	case SHRINE_THAUMATURGIC: {   /* every plain chest of the level opened is closed again, with a new seed */
		int nRefilled = 0;
		for (UsedObject &t : aObjects)
			if ((t.tObject._otype == OBJ_CHEST1 || t.tObject._otype == OBJ_CHEST2 || t.tObject._otype == OBJ_CHEST3) && t.bUsed) {
				t.tObject._oRndSeed = GetRndSeed();
				t.bUsed = false;
				nRefilled += gpEngine->ObjectReset(t.tObject._ox, t.tObject._oy);
			}
		char szLine[96];
		snprintf(szLine, sizeof(szLine), "  %d chests refilled in rooms filled", nRefilled);
		gpEngine->Log(szLine);
		return 1;
	}
	case SHRINE_GLIMMERING:   /* every magic item the player has identified */
		for (const ShrineItem &t : ShrineItems())
			if (t.t.nQuality >= 4 && !t.t.bIdentified)
				gpEngine->UserIdentifyItem(t.t.nItemId);
		return 1;
	case SHRINE_MYSTERIOUS: {   /* -1 to each stat, +6 to one */
		for (int nStat : { STAT_D2_STR, STAT_D2_ENERGY, STAT_D2_DEX, STAT_D2_VIT })
			gpEngine->UserAddStat(nStat, -1);
		static const int kStats[4] = { STAT_D2_STR, STAT_D2_ENERGY, STAT_D2_DEX, STAT_D2_VIT };
		gpEngine->UserAddStat(kStats[random_(0, 4)], 6);
		return 1;
	}
	case SHRINE_EERIE: gpEngine->UserAddStat(STAT_D2_ENERGY, 2); return 1;
	case SHRINE_ABANDONED: gpEngine->UserAddStat(STAT_D2_DEX, 2); return 1;
	case SHRINE_CREEPY: gpEngine->UserAddStat(STAT_D2_STR, 2); return 1;
	case SHRINE_QUIET: gpEngine->UserAddStat(STAT_D2_VIT, 2); return 1;
	case SHRINE_FASCINATING: ShrineSpellUp(SPL_FIREBOLT, 2); ShrineManaCost(); return 1;
	case SHRINE_SACRED: ShrineSpellUp(SPL_CBOLT, 2); ShrineManaCost(); return 1;
	case SHRINE_ORNATE: ShrineSpellUp(SPL_HBOLT, 2); ShrineManaCost(); return 1;
	case SHRINE_ENCHANTED: {   /* every spell known one up, then one of them two down */
		std::vector<int> aKnown;
		for (int j = SPL_FIREBOLT; j < MAX_SPELLS; j++) {
			const int nSkill = SpellSkill(j);
			if (nSkill >= 0 && gpEngine->ItemUserSkillLevel(nSkill) > 0)
				aKnown.push_back(j);
		}
		if (aKnown.size() > 1) {
			for (int j : aKnown)
				ShrineSpellUp(j, 1);
			int r;
			do {
				r = random_(0, MAX_SPELLS);
			} while (std::find(aKnown.begin(), aKnown.end(), r + 1) == aKnown.end());
			const int nSkill = SpellSkill(r + 1);
			const int nLevel = gpEngine->ItemUserSkillLevel(nSkill);
			gpEngine->ItemUserSetSkill(nSkill, nLevel > 2 ? nLevel - 2 : 1);   // Diablo goes to 0: a skill here keeps 1
		}
		return 1;
	}
	case SHRINE_DIVINE: {   /* two potions, and full life and mana */
		if (2 * nLevel < 7) {
			ObjectTypeItem(nLevel, nDifficulty, FALSE, ITYPE_MISC, IMISC_FULLMANA);
			ObjectTypeItem(nLevel, nDifficulty, FALSE, ITYPE_MISC, IMISC_FULLHEAL);
		} else {
			ObjectTypeItem(nLevel, nDifficulty, FALSE, ITYPE_MISC, IMISC_FULLREJUV);
			ObjectTypeItem(nLevel, nDifficulty, FALSE, ITYPE_MISC, IMISC_FULLREJUV);
		}
		int nMaxLife = 0, nMaxMana = 0;
		gpEngine->ItemUserLife(NULL, &nMaxLife, NULL, &nMaxMana);
		gpEngine->ItemUserHeal(nMaxLife, nMaxMana);
		return 1;
	}
	case SHRINE_RELIGIOUS:   /* every item repaired */
		for (const ShrineItem &t : ShrineItems())
			if (ItemStat(t, STAT_D2_MAXDUR) > 0)
				ItemSetStat(t, STAT_D2_DUR, ItemStat(t, STAT_D2_MAXDUR));
		return 1;
	case SHRINE_STONE:   /* every staff's charges full */
		for (const ShrineItem &t : ShrineItems()) {
			if (t.nType != ITYPE_STAFF)
				continue;
			gpEngine->UserTargetItem(t.t.nItemId);
			int anLayers[8], anValues[8];
			const int n = gpEngine->SkillItemStats(STAT_D2_CHARGED, anLayers, anValues, 8);
			for (int k = 0; k < n && k < 8; k++)
				gpEngine->SkillSetItemStat(STAT_D2_CHARGED, anLayers[k], (anValues[k] & 0xFF00) | ((anValues[k] >> 8) & 0xFF));
		}
		return 1;
	case SHRINE_HIDDEN: {   /* worn items +10 durability, then one of them -20 */
		std::vector<ShrineItem> aWorn;
		for (const ShrineItem &t : ShrineItems())
			if (t.t.nPlace == 0 && ItemStat(t, STAT_D2_MAXDUR) > 0)
				aWorn.push_back(t);
		if (aWorn.empty())
			return 1;
		for (const ShrineItem &t : aWorn) {
			const int nMax = ItemStat(t, STAT_D2_MAXDUR) + 10;
			ItemSetStat(t, STAT_D2_MAXDUR, nMax);
			const int nDur = ItemStat(t, STAT_D2_DUR) + 10;
			ItemSetStat(t, STAT_D2_DUR, nDur > nMax ? nMax : nDur);
		}
		/* Diablo rolls a body place until one holds such an item: its NUM_INVLOC places are not Diablo II's, so the roll
		 * picks among the items themselves */
		const ShrineItem &t = aWorn[random_(0, (int)aWorn.size())];
		const int nMax = ItemStat(t, STAT_D2_MAXDUR) - 20, nDur = ItemStat(t, STAT_D2_DUR) - 20;
		ItemSetStat(t, STAT_D2_MAXDUR, nMax <= 0 ? 1 : nMax);
		ItemSetStat(t, STAT_D2_DUR, nDur <= 0 ? 1 : nDur);
		return 1;
	}
#ifdef HELLFIRE
	case SHRINE_SHIMMERING: {   /* full mana */
		int nMaxMana = 0;
		gpEngine->ItemUserLife(NULL, NULL, NULL, &nMaxMana);
		gpEngine->ItemUserHeal(0, nMaxMana);
		return 1;
	}
	case SHRINE_SOLAR: {   /* a stat by the hour (the server's clock; Diablo reads the player's): 21-3 Vitality, 19-20
		                    * Magic, 13-18 Strength, 5-12 Dexterity, 4 nothing */
		const time_t tNow = time(NULL);
		const int nHour = localtime(&tNow)->tm_hour;
		if (nHour > 20 || nHour < 4)
			gpEngine->UserAddStat(STAT_D2_VIT, 2);
		else if (nHour > 18)
			gpEngine->UserAddStat(STAT_D2_ENERGY, 2);
		else if (nHour > 12)
			gpEngine->UserAddStat(STAT_D2_STR, 2);
		else if (nHour > 4)
			gpEngine->UserAddStat(STAT_D2_DEX, 2);
		return 1;
	}
	case SHRINE_TOWN: {   /* a town portal (MIS_TOWN): the Town Portal spell cast for the player */
		const int nSkill = SpellSkill(SPL_TOWN);
		if (nSkill >= 0)
			gpEngine->UserCastSkill(nSkill, 1);
		return 1;
	}
	case SHRINE_OILY: {   /* +2 to the class's stat, then a fire wall on the player (MIS_FIREWALL from player 0, so at his
		                   * level; Hellfire's AddFirewall gives level x 8 a tick) */
		static const struct { const char *szClass; int nStr, nMag, nDex, nVit; } kOily[] = {
			{ "dwr", 2, 0, 0, 0 }, { "drg", 0, 0, 2, 0 }, { "dsr", 0, 2, 0, 0 }, { "dmk", 1, 0, 1, 0 },
			/* Diablo II's classes can't use a shrine (2026-12-18, the owner) */
		};
		for (const auto &t : kOily)
			if (!strcmp(t.szClass, gszShrineClass)) {
				if (t.nStr) gpEngine->UserAddStat(STAT_D2_STR, t.nStr);
				if (t.nMag) gpEngine->UserAddStat(STAT_D2_ENERGY, t.nMag);
				if (t.nDex) gpEngine->UserAddStat(STAT_D2_DEX, t.nDex);
				if (t.nVit) gpEngine->UserAddStat(STAT_D2_VIT, t.nVit);
			}
		ShrineMissile("darkening:Fire Wall", -1, -1);
		return 1;
	}
	case SHRINE_GLOWING: {   /* above 5000 experience: Magic +5 and a twentieth of it lost; below, Magic + experience /
		                      * 1000 and all of it lost (Hellfire's own: xpLoss stays 0) */
		const int nExp = gpEngine->ItemUserStat(STAT_D2_EXP);
		if (nExp > 5000) {
			gpEngine->UserAddStat(STAT_D2_ENERGY, 5);
			UserExperience(-(nExp - (int)((double)nExp * 0.95)));
		} else {
			if (nExp / 1000)
				gpEngine->UserAddStat(STAT_D2_ENERGY, nExp / 1000);
			UserExperience(-nExp);
		}
		return 1;
	}
	case SHRINE_MENDICANT: {   /* half his gold to experience */
		const int nGold = gpEngine->ItemUserStat(STAT_D2_GOLD) / 2;
		UserExperience(nGold);
		gpEngine->UserAddStat(STAT_D2_GOLD, -nGold);
		return 1;
	}
	case SHRINE_SPARKLING:   /* 1000 x the dungeon level in experience, then a Flash from the shrine (MIS_FLASH from
		                      * player 0: his level's dice, no spell level) */
		UserExperience(1000 * nLevel);
		ShrineMissile("darkening:Flash", gnShrineX, gnShrineY);
		return 1;
	case SHRINE_MURPHYS: {   /* each worn item in turn, 1 in 3: the first that can lose durability loses half; if
		                      * none did, a third of his gold. Diablo goes through its body places in their order; here
		                      * the worn items in Diablo II's */
		bool bBroke = false;
		for (const ShrineItem &t : ShrineItems()) {
			if (t.t.nPlace != 0 || random_(0, 3) != 0)
				continue;
			if (ItemStat(t, STAT_D2_MAXDUR) > 0) {   /* not indestructible */
				const int nDur = ItemStat(t, STAT_D2_DUR);
				if (nDur) {
					ItemSetStat(t, STAT_D2_DUR, nDur / 2);
					bBroke = true;
					break;
				}
			}
		}
		if (!bBroke) {
			const int nGold = gpEngine->ItemUserStat(STAT_D2_GOLD);
			gpEngine->UserAddStat(STAT_D2_GOLD, -(nGold / 3));
		}
		return 1;
	}
#endif
	case SHRINE_ELDRITCH: {   /* inventory and belt: healing and mana potions to Rejuvenation, the full ones to Full */
		if (gpEngine->nSize < (int)(offsetof(IblisEngine, UserItemSetBase) + sizeof(void *)) || !gpEngine->UserItemSetBase)
			return 0;
		const char *szRejuv = ItemCode(ItemMiscIdIdx(IMISC_REJUV)), *szFull = ItemCode(ItemMiscIdIdx(IMISC_FULLREJUV));
		for (const ShrineItem &t : ShrineItems()) {
			if (t.t.nPlace != 1 && t.t.nPlace != 2)
				continue;
			int nMisc = -1;   /* the base's Diablo misc id, by its code */
			for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID && nMisc < 0; i++)
				if (AllItemsList[i].itype == ITYPE_MISC && ItemCode(i) && !strcmp(ItemCode(i), t.t.szCode))
					nMisc = AllItemsList[i].iMiscId;
			if ((nMisc == IMISC_HEAL || nMisc == IMISC_MANA) && szRejuv)
				gpEngine->UserItemSetBase(t.t.nItemId, szRejuv);
			else if ((nMisc == IMISC_FULLHEAL || nMisc == IMISC_FULLMANA) && szFull)
				gpEngine->UserItemSetBase(t.t.nItemId, szFull);
		}
		return 1;
	}
	case SHRINE_SECLUDED: {   /* the whole level's map */
		RevealLevel(gnShrineLevelId);
		return 1;
	}
	case SHRINE_GLOOMY:   /* armor +2 defense, weapons -1 most damage */
	case SHRINE_WEIRD:    /* weapons +1 most damage */
		for (const ShrineItem &t : ShrineItems()) {
			if (t.t.nPlace == 2 || t.t.nPlace == 3)
				continue;
			if (o._oVar1 == SHRINE_GLOOMY && IsArmor(t.nType))
				ItemSetStat(t, STAT_D2_ARMOR, ItemStat(t, STAT_D2_ARMOR) + 2);
			else if (IsWeapon(t.nType))
				ItemMaxDamage(t, o._oVar1 == SHRINE_GLOOMY ? -1 : 1);
		}
		return 1;
	}
	return 0;
}

/* objects.cpp's own, which its header doesn't declare */
void OperateL1LDoor(int pnum, int oi, DIABOOL sendflag);
void OperateL1RDoor(int pnum, int oi, DIABOOL sendflag);
void OperateL2LDoor(int pnum, int oi, BOOL sendflag);
void OperateL2RDoor(int pnum, int oi, DIABOOL sendflag);
void OperateL3LDoor(int pnum, int oi, DIABOOL sendflag);
void OperateL3RDoor(int pnum, int oi, DIABOOL sendflag);

static int UseDoor(UsedLevel &tLevel, UsedObject &tUsed, int nLevel)
{
	ObjectStruct &o = tUsed.tObject;
	if (o._oVar4 == 1 && gpEngine->ObjectSquareTaken(o._ox, o._oy))
		return 0;   // something in the doorway: it stays open
	pLevelPieces = (BYTE *)gaLevelPieces;
	gtAi.nLevelId = -1;   // Diablo's squares are this level's for the door
	currlevel = DungeonLevel(nLevel);
	leveltype = InitLevelType(nLevel);
	memcpy(&dPiece[0][0], tLevel.aPieces.data(), sizeof(dPiece));
	memset(dMonster, 0, sizeof(dMonster));
	memset(dItem, 0, sizeof(dItem));
	memset(dDead, 0, sizeof(dDead));
	const int oi = 0;
	object[oi] = o;
	deltaload = FALSE;
	const int nWas = o._oVar4;
	switch (o._otype) {
	case OBJ_L1LDOOR: OperateL1LDoor(myplr, oi, FALSE); break;
	case OBJ_L1RDOOR: OperateL1RDoor(myplr, oi, FALSE); break;
	case OBJ_L2LDOOR: OperateL2LDoor(myplr, oi, FALSE); break;
	case OBJ_L2RDOOR: OperateL2RDoor(myplr, oi, FALSE); break;
	case OBJ_L3LDOOR: OperateL3LDoor(myplr, oi, FALSE); break;
	case OBJ_L3RDOOR: OperateL3RDoor(myplr, oi, FALSE); break;
	}
	o = object[oi];
	int nChanged = 0;
	for (int x = 0; x < MAXDUNX; x++)
		for (int y = 0; y < MAXDUNY; y++) {
			int &nOld = tLevel.aPieces[x * DUN_MOST + y];
			const int nPiece = dPiece[x][y];
			if (nPiece == nOld)
				continue;
			nOld = nPiece;
			BYTE nSol = nPiece > 0 && (size_t)nPiece <= tLevel.aSol.size() ? tLevel.aSol[nPiece - 1] : 0;
			if (x == o._ox && y == o._oy)
				nSol &= ~1;   // the door's own square: the door object blocks it while closed (IsDoorPiece)
			gpEngine->ObjectSetSquare(x, y, nPiece > 0 ? nPiece - 1 : 0xFFFF, nSol);
			nChanged++;
		}
	if (o._oVar4 != nWas)
		gpEngine->ObjectSetMode(o._oVar4 == 1 ? 2 : 0, 1);   // opened or closed, and it can be used again
	return nChanged;
}

/* a lever (OperateLever: OBJ_LEVER, and level 16's skull switches OBJ_SWITCHSKL), run with the level's objects and
 * squares as the players left them: the lever is thrown, and once every switch of its group (_oVar8) is, ObjChangeMap
 * puts pdungeon's megatiles over its range (_oVar1 to _oVar4: on level 16 the "b" quads DRLG_LoadDiabQuads kept, the
 * ways into Diablo's quarters). Each changed square goes to the engine with its SOL. Returns the squares changed. */
void OperateLever(int pnum, int i);   // objects.cpp (not in its header)
void OperateBookLever(int pnum, int i);
void OperateSChambBk(int pnum, int i);
extern "C" int DarkeningQuestSetVar2(unsigned int nPlayerId, int nDifficulty, int nQuest, int nVar2);   /* darkening_quests.cpp */
/* objects.cpp OperatePedistal's squares, up to the stones the player has laid (gnPedestalStones, from his Valor quest's
 * state: darkening_quests.cpp takes each stone, PlrHasItem and RemoveInvItem, in the object event before this): each
 * stone opens its part of the piece (ObjChangeMap), the third the rest (_oVar1 to _oVar4). Not done: Blood2.DUN's
 * objects (LoadMapObjs), the stones shown on the pedestal (its _oAnimFrame). */
static int gnPedestalStones;
static void OperatePedistalTo(int pnum, int i)
{
	ObjectStruct &o = object[i];
	while (o._oVar6 < gnPedestalStones && o._oVar6 < 3) {
		o._oVar6++;
		o._oAnimFrame++;
		if (o._oVar6 == 1) {
			PlaySfxLoc(LS_PUDDLE, o._ox, o._oy);
			ObjChangeMap(setpc_x, setpc_y + 3, setpc_x + 2, setpc_y + 7);
		}
		if (o._oVar6 == 2) {
			PlaySfxLoc(LS_PUDDLE, o._ox, o._oy);
			ObjChangeMap(setpc_x + 6, setpc_y + 3, setpc_x + setpc_w, setpc_y + 7);
		}
		if (o._oVar6 == 3) {
			PlaySfxLoc(LS_BLODSTAR, o._ox, o._oy);
			ObjChangeMap(o._oVar1, o._oVar2, o._oVar3, o._oVar4);
			o._oSelFlag = 0;
		}
	}
}
extern "C" int DarkeningQuestVar2(unsigned int nPlayerId, int nDifficulty, int nQuest);   /* darkening_quests.cpp */
extern "C" int DarkeningQuestVar1(unsigned int nPlayerId, int nDifficulty, int nQuest);
static int UseLever(UsedLevel &tLevel, UsedObject &tUsed, int nLevel, int *pnFirstX, int *pnFirstY, void (*pfnOperate)(int, int) = OperateLever,
    int bSelectable = 0)
{
	*pnFirstX = *pnFirstY = -1;
	char szName[64];
	pLevelPieces = (BYTE *)gaLevelPieces;
	gtAi.nLevelId = -1;   // Diablo's squares are this level's for the lever
	setlevel = IsSetLevel(nLevel);
	currlevel = DungeonLevel(nLevel);
	leveltype = InitLevelType(nLevel);
	if (pMegaTiles)
		mem_free_dbg(pMegaTiles);
	pMegaTiles = LoadFileInMem(TilesetFile(nLevel, "TIL", szName, sizeof(szName)), NULL);
	memcpy(&dPiece[0][0], tLevel.aPieces.data(), sizeof(dPiece));
	if (tLevel.aDungeon.size() == sizeof(dungeon))
		memcpy(&dungeon[0][0], tLevel.aDungeon.data(), sizeof(dungeon));
	if (tLevel.aPreDungeon.size() == sizeof(pdungeon))
		memcpy(&pdungeon[0][0], tLevel.aPreDungeon.data(), sizeof(pdungeon));
	/* the level's objects, the used ones thrown (OperateLever reads the other switches of the group) */
	int oi = -1;
	nobjects = 0;
	for (UsedObject &t : tLevel.aObjects) {
		if (nobjects >= MAXOBJECTS)
			break;
		object[nobjects] = t.tObject;
		if (t.bUsed && &t != &tUsed)
			object[nobjects]._oSelFlag = 0;
		objectactive[nobjects] = nobjects;
		if (&t == &tUsed)
			oi = nobjects;
		nobjects++;
	}
	if (oi < 0)
		return 0;
	deltaload = FALSE;
	setpc_x = tLevel.nSetX;
	setpc_y = tLevel.nSetY;
	pfnOperate(myplr, oi);
	tUsed.tObject = object[oi];
	tLevel.aDungeon.assign(&dungeon[0][0], &dungeon[0][0] + DMAXX * DMAXY);
	int nChanged = 0;
	for (int x = 0; x < MAXDUNX; x++)
		for (int y = 0; y < MAXDUNY; y++) {
			int &nOld = tLevel.aPieces[x * DUN_MOST + y];
			const int nPiece = dPiece[x][y];
			if (nPiece == nOld)
				continue;
			nOld = nPiece;
			const BYTE nSol = nPiece > 0 && (size_t)nPiece <= tLevel.aSol.size() ? tLevel.aSol[nPiece - 1] : 0;
			gpEngine->ObjectSetSquare(x, y, nPiece > 0 ? nPiece - 1 : 0xFFFF, nSol);
			if (!nChanged++)
				*pnFirstX = x, *pnFirstY = y;
		}
	gpEngine->ObjectSetMode(2, bSelectable);   // thrown; a book can still be read
	return nChanged;
}

/* Diablo's traps, fired by Iblis-Engine 0330's ObjectTrap: an unseen trap monster at the trap's square, at the dungeon
 * level, casts the Darkening's skill for Diablo's missile at the player (darkening_spells.cpp's SpellDamage gives a
 * trap's damage from that level; the arrows' rows grow with it). Devilution objects.cpp: OperateChest's trap (a
 * trapped chest's _oVar4: arrow, fire arrow, Nova; Hellfire's Ring of Fire, potion and mana thieves) and Obj_Trap
 * (a wall trap, OBJ_TRAPL or OBJ_TRAPR, whose _oVar1/_oVar2 is the door, lever, chest or sarcophagus it watches, fires
 * its _oVar3, Diablo's arrow, Fire Bolt or lightning, once that is opened or used). Differences: a wall trap's missile
 * starts one square out of the wall, toward what it watches (Diablo II's missiles end on a wall they start in). A wall
 * trap aims as Obj_Trap: at the player when he stands beside what it watches, else at that (Iblis-Engine 0386's
 * ObjectTrapAt; nWatchX < 0 for a chest's, which OperateChest aims at the player who opened it). */
static int FireTrap(int nMissile, int nDlvl, int nSquareX, int nSquareY, int nWatchX = -1, int nWatchY = -1)
{
	const char *szSkill = NULL;
	int nSkillLevel = 1;
	switch (nMissile) {
	case MIS_ARROW: szSkill = "darkening:Trap Arrow"; nSkillLevel = nDlvl; break;
	case MIS_FARROW: szSkill = "darkening:Trap Fire Arrow"; nSkillLevel = nDlvl; break;
	case MIS_FIREBOLT: szSkill = "darkening:Firebolt"; nSkillLevel = 5; break;   /* 16 + 2 x 5 = Diablo's 26 a tick for a trap's */
	case MIS_LIGHTCTRL: szSkill = "darkening:Lightning"; nSkillLevel = 4; break;   /* its segments' 8 ticks (AddLightning) */
	case MIS_NOVA: szSkill = "darkening:Nova"; break;
#ifdef HELLFIRE
	case MIS_FIRERING: szSkill = "darkening:Ring of Fire"; break;
#endif
	default: break;
	}
	char szLine[160];
	if (!szSkill || gpEngine->nSize < (int)(offsetof(IblisEngine, ObjectTrap) + sizeof(void *)) || !gpEngine->ObjectTrap) {
		snprintf(szLine, sizeof(szLine), "trap at %d,%d: missile %d waits (AUDIT 3.2)", nSquareX, nSquareY, nMissile);
		gpEngine->Log(szLine);
		return 0;
	}
	const int bFired = nWatchX >= 0 && gpEngine->nSize >= (int)(offsetof(IblisEngine, ObjectTrapAt) + sizeof(void *)) && gpEngine->ObjectTrapAt
	    ? gpEngine->ObjectTrapAt(szSkill, nSkillLevel, nDlvl, nSquareX, nSquareY, 100, nWatchX, nWatchY)
	    : gpEngine->ObjectTrap(szSkill, nSkillLevel, nDlvl, nSquareX, nSquareY, 100);
	snprintf(szLine, sizeof(szLine), "trap at %d,%d: %s, level %d%s", nSquareX, nSquareY, szSkill, nDlvl, bFired ? "" : ": not fired");
	gpEngine->Log(szLine);
	return bFired;
}

#ifdef HELLFIRE
/* the base's Diablo misc id, by its code (-1 for none) */
static int MiscIdOf(const char *szCode)
{
	for (int i = 0; AllItemsList[i].iLoc != ILOC_INVALID; i++)
		if (AllItemsList[i].itype == ITYPE_MISC && ItemCode(i) && !strcmp(ItemCode(i), szCode))
			return AllItemsList[i].iMiscId;
	return -1;
}
/* Hellfire's trapped chests' thieves, on the player who opened it (Diablo: a player within two squares of the chest).
 * AddStealPotions: each belt potion, one in two: a full healing or full mana one becomes a plain one, a plain one is
 * gone, a rejuvenation one becomes healing or mana, a full rejuvenation one full mana, full healing or rejuvenation;
 * the pod's pop. Diablo goes through its belt's slots in order; here the belt's potions in Diablo II's order. */
static void StealPotions(int nX, int nY)
{
	bool bSound = false;
	for (const ShrineItem &t : ShrineItems()) {
		if (t.t.nPlace != 2)
			continue;
		const int nMisc = MiscIdOf(t.t.szCode);
		if (nMisc < 0)
			continue;
		if (random_(205, 2))
			continue;
		int nTo = -1;
		switch (nMisc) {
		case IMISC_FULLHEAL: nTo = IMISC_HEAL; break;
		case IMISC_FULLMANA: nTo = IMISC_MANA; break;
		case IMISC_HEAL:
		case IMISC_MANA:
			gpEngine->UserTargetItem(t.t.nItemId);
			gpEngine->SkillDestroyItem();
			break;
		case IMISC_REJUV: nTo = random_(205, 2) ? IMISC_MANA : IMISC_HEAL; break;
		case IMISC_FULLREJUV: {
			const int r = random_(205, 3);
			nTo = r == 0 ? IMISC_FULLMANA : r == 1 ? IMISC_FULLHEAL : IMISC_REJUV;
			break;
		}
		default:
			continue;
		}
		if (nTo >= 0 && gpEngine->nSize >= (int)(offsetof(IblisEngine, UserItemSetBase) + sizeof(void *)) && gpEngine->UserItemSetBase)
			gpEngine->UserItemSetBase(t.t.nItemId, ItemCode(ItemMiscIdIdx(nTo)));
		if (!bSound) {
			PlaySfxLoc(IS_POPPOP5, nX, nY);
			bSound = true;
		}
	}
}
/* AddManaTrap: his mana gone, and the pig's squeal (TSFX_COW7) */
static void StealMana(int nX, int nY)
{
	int nMana = 0;
	gpEngine->ItemUserLife(NULL, NULL, &nMana, NULL);
	if (nMana > 0)
		gpEngine->UserAddStat(STAT_D2_MANA, -nMana);
	PlaySfxLoc(TSFX_COW7, nX, nY);
}
#endif

/* after an object is opened or used: its own trap (a trapped chest's), then the wall traps watching it */
static void SetOffTraps(UsedLevel &tLevel, UsedObject &tUsed, int nDlvl)
{
	ObjectStruct &o = tUsed.tObject;
	if (o._oTrapFlag && o._otype >= OBJ_TCHEST1 && o._otype <= OBJ_TCHEST3) {
		static const int kChest[] = { MIS_ARROW, MIS_FARROW, MIS_NOVA,
#ifdef HELLFIRE
			MIS_FIRERING, MIS_STEALPOTS, MIS_MANATRAP,
#endif
		};
		const int nKind = o._oVar4 >= 0 && o._oVar4 < (int)(sizeof(kChest) / sizeof(kChest[0])) ? kChest[o._oVar4] : MIS_ARROW;
#ifdef HELLFIRE
		if (nKind == MIS_STEALPOTS)
			StealPotions(o._ox, o._oy);
		else if (nKind == MIS_MANATRAP)
			StealMana(o._ox, o._oy);
		else
#endif
			FireTrap(nKind, nDlvl, o._ox, o._oy);
		o._oTrapFlag = FALSE;
		NoteTrap(tLevel.nLevelId, tLevel.nGameSeed, o._ox, o._oy, false);
	}
	bool bSetOff;
	switch (o._otype) {
	case OBJ_L1LDOOR: case OBJ_L1RDOOR: case OBJ_L2LDOOR: case OBJ_L2RDOOR: case OBJ_L3LDOOR: case OBJ_L3RDOOR:
		bSetOff = o._oVar4 != 0;   /* open or blocked */
		break;
	case OBJ_LEVER: case OBJ_CHEST1: case OBJ_CHEST2: case OBJ_CHEST3: case OBJ_SWITCHSKL: case OBJ_SARC:
		bSetOff = tUsed.bUsed;
		break;
	default:
		bSetOff = false;
		break;
	}
	if (!bSetOff)
		return;
	for (UsedObject &t : tLevel.aObjects) {
		ObjectStruct &w = t.tObject;
		if ((w._otype != OBJ_TRAPL && w._otype != OBJ_TRAPR) || w._oVar4 != 0 || w._oVar1 != o._ox || w._oVar2 != o._oy)
			continue;
		w._oVar4 = 1;
		const int dx = w._oVar1 > w._ox ? 1 : w._oVar1 < w._ox ? -1 : 0, dy = w._oVar2 > w._oy ? 1 : w._oVar2 < w._oy ? -1 : 0;
		FireTrap(w._oVar3, nDlvl, w._ox + dx, w._oy + dy, w._oVar1, w._oVar2);
		PlaySfxLoc(IS_TRAP, o._ox, o._oy);
		o._oTrapFlag = FALSE;   /* OperateTrap: the object it watched is no longer trapped */
		NoteTrap(tLevel.nLevelId, tLevel.nGameSeed, o._ox, o._oy, false);
	}
}

/* a Diablo object of a level of the game at a quest event's square (the object event's, before UseObject runs): its
 * _oVar2 and _oVar8, for darkening_quests.cpp's story books (OperateStoryBook's text, Na-Krul's tomes); 1 when found.
 * A "diablo:" level's from darkening_diablo.dll. */
extern "C" __declspec(dllexport) int DarkeningObjectVars(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nX, int nY, const char *szObject,
    int *pnVar2, int *pnVar8)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end() || !szObject)
		return 0;
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		typedef int (*VarsFn)(int, unsigned int, int, int, int, const char *, int *, int *);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		VarsFn pfn = hDiablo ? (VarsFn)GetProcAddress(hDiablo, "DarkeningObjectVars") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nX, nY, szObject, pnVar2, pnVar8) : 0;
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	if ((nLevel < 1 || nLevel > 24) && !IsSetLevel(nLevel))
		return 0;
	UsedLevel *pLevel = ObjectsOf(nLevelId, nLevel, nGameSeed, nDifficulty);
	if (!pLevel)
		return 0;
	const UsedObject *pFound = NULL;
	for (const UsedObject &t : pLevel->aObjects) {
		const int ot = t.tObject._otype;
		const char *szRow = ot >= 0 && ot < (int)(sizeof(kObjectRow) / sizeof(kObjectRow[0])) ? kObjectRow[ot] : NULL;
		if (szRow && IsRowOf(szRow + 7, szObject) && abs(t.tObject._ox - nX) <= 1 && abs(t.tObject._oy - nY) <= 1
		    && (!pFound || abs(t.tObject._ox - nX) + abs(t.tObject._oy - nY) < abs(pFound->tObject._ox - nX) + abs(pFound->tObject._oy - nY)))
			pFound = &t;
	}
	if (!pFound)
		return 0;
	*pnVar2 = pFound->tObject._oVar2;
	*pnVar8 = pFound->tObject._oVar8;
	return 1;
}

/* Diablo's TryDisarm (objects.cpp) for the Rogue's Trap Disarm, on the Darkening's own objects: the Diablo object at a
 * square of a level of the game (within one square, the nearest). With its _oTrapFlag set, rnd(100) <= 2 x Dexterity
 * - 5 x the dungeon level disarms it: every wall trap watching it is spent (_oVar4 1) and its flag clears; a trapped
 * chest's own flag clears too in Diablo (1.07 on) but not in Hellfire, whose TryDisarm leaves that out, so a disarmed
 * trapped chest there still fires. nRoll is the caster's 0 to 99. Returns -1 when no Diablo object of a Darkening level
 * is there (the caller reads Diablo II's own trap), 0 when it isn't trapped, 1 disarmed, 2 failed; *pnChance and
 * *pnDlvl give the chance and the dungeon level. */
extern "C" __declspec(dllexport) int DarkeningTryDisarm(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nX, int nY, int nDexterity,
    int nRoll, int *pnChance, int *pnDlvl)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return -1;
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE   /* the level is darkening_diablo.dll's: so are its objects */
		typedef int (*DisarmFn)(int, unsigned int, int, int, int, int, int, int *, int *);
		HMODULE hDiablo = LoadDiablo() ? GetModuleHandleA("darkening_diablo.dll") : NULL;
		DisarmFn pfn = hDiablo ? (DisarmFn)GetProcAddress(hDiablo, "DarkeningTryDisarm") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nX, nY, nDexterity, nRoll, pnChance, pnDlvl) : -1;
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	if ((nLevel < 1 || nLevel > 24) && !IsSetLevel(nLevel))
		return -1;
	UsedLevel *pLevel = ObjectsOf(nLevelId, nLevel, nGameSeed, nDifficulty);
	if (!pLevel)
		return -1;
	UsedObject *pUsed = NULL;
	for (UsedObject &t : pLevel->aObjects)
		if (abs(t.tObject._ox - nX) <= 1 && abs(t.tObject._oy - nY) <= 1
		    && (!pUsed || abs(t.tObject._ox - nX) + abs(t.tObject._oy - nY) < abs(pUsed->tObject._ox - nX) + abs(pUsed->tObject._oy - nY)))
			pUsed = &t;
	if (!pUsed)
		return -1;
	ObjectStruct &o = pUsed->tObject;
	const int nDlvl = DungeonLevel(nLevel);
	*pnDlvl = nDlvl;
	*pnChance = 2 * nDexterity - 5 * nDlvl;
	if (!o._oTrapFlag)
		return 0;
	if (nRoll > *pnChance)
		return 2;
	for (UsedObject &t : pLevel->aObjects) {
		ObjectStruct &w = t.tObject;
		if ((w._otype == OBJ_TRAPL || w._otype == OBJ_TRAPR) && w._oVar1 == o._ox && w._oVar2 == o._oy) {
			w._oVar4 = 1;
			o._oTrapFlag = FALSE;
		}
	}
#ifndef HELLFIRE
	if (o._otype >= OBJ_TCHEST1 && o._otype <= OBJ_TCHEST3)
		o._oTrapFlag = FALSE;
#endif
	NoteTrap(nLevelId, nGameSeed, o._ox, o._oy, o._oTrapFlag != FALSE);
	return 1;
}

int FindValidShrine(int i);   /* objects.cpp */
/* The Sunless Sea's standing stones on level 12: of the four the three together light up; the one apart doesn't. Which one, by its square from the
 * cave mouth (0 to 3, 3 the false one; -1 none) */
extern const int kSeaStones[4][2] = { { -10, 3 }, { -8, 4 }, { -10, 6 }, { -4, 11 } };
int DarkeningSeaStone(int nLevelId, int nX, int nY)
{
	int nMouthX, nMouthY;
	if (!DarkeningExitAt(nLevelId, 3, &nMouthX, &nMouthY))
		return -1;
	for (int i = 0; i < 4; i++)
		if (abs(nMouthX + kSeaStones[i][0] - nX) <= 1 && abs(nMouthY + kSeaStones[i][1] - nY) <= 1)
			return i;
	return -1;
}
/* Shadowfang's room on level 14: three standing stones about the lever's end of it, each lit by a touch; and the lever, which goes over once they are. By
 * their squares from the portal's */
extern const int kForgeStones[3][2] = { { 0, 14 }, { 4, 14 }, { 4, 10 } }, kForgeLever[2] = { -6, 12 };
extern "C" int DarkeningDungeonLevelOf(int nLevelId);
bool DarkeningForgeWay(unsigned int nSeed);   /* darkening_quests.cpp */
static int UseStays(const IblisObjectOperate *)   /* the Hellforge: what it does is the quest's (darkening_quests.cpp) */
{
	return 1;
}
/* a barrel of the store on level 15 breaks as Diablo's do, with nothing in it: the barrel was the key */
static int UseKeyBarrel(const IblisObjectOperate *pOperate)
{
	PlaySfxLoc(IS_BARREL, (pOperate->nX - pOperate->nOriginX) >> 1, (pOperate->nY - pOperate->nOriginY) >> 1);
	gpEngine->ObjectSetMode(1, 0);
	return 1;
}
/* the errands' pool (it stays, to be used again) and the Wanderer's Chest (shut till its key opens it): errands.h has done the rest */
bool DarkeningErrandChest(unsigned int nSeed);   /* darkening_quests.cpp */
static int UseClearwater(const IblisObjectOperate *pOperate)
{
	PlaySfxLoc(LS_FOUNTAIN, (pOperate->nX - pOperate->nOriginX) >> 1, (pOperate->nY - pOperate->nOriginY) >> 1);
	return 1;
}
static int UseWanderersChest(const IblisObjectOperate *pOperate)
{
	if (DarkeningErrandChest(pOperate->nGameSeed)) {
		PlaySfxLoc(IS_CHEST, (pOperate->nX - pOperate->nOriginX) >> 1, (pOperate->nY - pOperate->nOriginY) >> 1);
		gpEngine->ObjectSetMode(2, 0);
	} else
		gpEngine->ObjectSetMode(0, 1);
	return 1;
}
static int UseTraveller(const IblisObjectOperate *)   /* what he had is out (the quest's event comes first) */
{
	gpEngine->ObjectSetMode(0, 0);
	return 1;
}
static int UseForgeLever(const IblisObjectOperate *pOperate)   /* over once it has opened the way (the quest's event comes first) */
{
	if (DarkeningForgeWay(pOperate->nGameSeed))
		gpEngine->ObjectSetMode(2, 0);
	return 1;
}
static int UseSeaStone(const IblisObjectOperate *pOperate)
{
	if (DarkeningDungeonLevelOf(pOperate->nLevelId) == 14) {
		gpEngine->ObjectSetMode(2, 0);
		return 1;
	}
	const int nStone = DarkeningSeaStone(pOperate->nLevelId, (pOperate->nX - pOperate->nOriginX) >> 1, (pOperate->nY - pOperate->nOriginY) >> 1);
	if (nStone >= 0 && nStone < 3)
		gpEngine->ObjectSetMode(2, 0);
	return 1;
}
static int UseObjectFor(const IblisObjectOperate *pOperate);
static int UseObject(const IblisObjectOperate *pOperate)
{
	gnDropPlayer = pOperate->nUserId;   /* a chest's or a barrel's uniques once for its user */
	const int nResult = UseObjectFor(pOperate);
	gnDropPlayer = 0;
	return nResult;
}
static int UseObjectFor(const IblisObjectOperate *pOperate)
{
	const auto itParam = gaLevelParams.find(pOperate->nLevelId);
	if (itParam == gaLevelParams.end())
		return 0;   // not a Darkening level
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE   /* the level is darkening_diablo.dll's: so are its objects */
		return LoadDiablo() && gpfnDiabloUseObject ? gpfnDiabloUseObject(pOperate) : 0;
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	if ((nLevel < 1 || nLevel > 24) && !IsSetLevel(nLevel))
		return 0;
	UsedLevel *pLevel = ObjectsOf(pOperate->nLevelId, nLevel, pOperate->nGameSeed, pOperate->nDifficulty);
	if (!pLevel)
		return 0;
	std::vector<UsedObject> *pObjects = &pLevel->aObjects;
	/* the object of this row at the square (a Diablo square is 2 x 2 sub-tiles from the level's corner) */
	const int nX = (pOperate->nX - pOperate->nOriginX) >> 1, nY = (pOperate->nY - pOperate->nOriginY) >> 1;
	/* Diablo's shrines are for Diablo's classes (the owner, 2026-12-18): a Diablo II class's click does nothing */
	const char *szColon = strchr(pOperate->szObject, ':');
	const char *szName = szColon ? szColon + 1 : pOperate->szObject;
	static const char *const kShrineRows[] = { "shrinel", "shriner", "goatshrine", "cauldron" };   /* and their _crypt, _hive */
	bool bShrine = false;
	for (const char *szRow : kShrineRows) {
		const size_t n = strlen(szRow);
		bShrine = bShrine || (!strncmp(szName, szRow, n) && (szName[n] == 0 || szName[n] == '_'));
	}
	if (bShrine) {
		static const char *const kDiabloClasses[] = { "dwr", "drg", "dsr", "dmk" };
		bool bDiablo = false;
		for (const char *szClass : kDiabloClasses)
			bDiablo = bDiablo || (pOperate->szUserClass && !strcmp(pOperate->szUserClass, szClass));
		if (!bDiablo) {
			char szNot[200];
			snprintf(szNot, sizeof(szNot), "%s at %d,%d: not for a %s (Diablo's classes only)", pOperate->szObject, nX, nY,
			         pOperate->szUserClass ? pOperate->szUserClass : "?");
			gpEngine->Log(szNot);
			return 0;
		}
	}
	UsedObject *pUsed = NULL;
	for (UsedObject &t : *pObjects) {
		const int ot = t.tObject._otype;
		const char *szRow = ot >= 0 && ot < (int)(sizeof(kObjectRow) / sizeof(kObjectRow[0])) ? kObjectRow[ot] : NULL;
		if (szRow && IsRowOf(szRow + 7, pOperate->szObject) && abs(t.tObject._ox - nX) <= 1 && abs(t.tObject._oy - nY) <= 1
		    && (!pUsed || abs(t.tObject._ox - nX) + abs(t.tObject._oy - nY) < abs(pUsed->tObject._ox - nX) + abs(pUsed->tObject._oy - nY)))
			pUsed = &t;
	}
	char szLine[200];
	if (!pUsed) {
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: no such object of Diablo's level %d there", pOperate->szObject, nX, nY, nLevel);
		gpEngine->Log(szLine);
		return 0;
	}
	ObjectStruct &o = pUsed->tObject;
	/* the haven's door, and its chest from a player who teleports past the door */
	if (nLevel == SET_LEVEL + SL_SANCTUMHALL && DarkeningHavenDoor(o._ox, o._oy) && !DarkeningHavenOpen(pOperate->nGameSeed, -1)) {
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: the haven's, shut", pOperate->szObject, o._ox, o._oy);
		gpEngine->Log(szLine);
		return 1;
	}
	switch (o._otype) {
	case OBJ_L1LDOOR: case OBJ_L1RDOOR: case OBJ_L2LDOOR: case OBJ_L2RDOOR: case OBJ_L3LDOOR: case OBJ_L3RDOOR: {
		const int nChanged = UseDoor(*pLevel, *pUsed, nLevel);
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: %s (%d squares changed)", pOperate->szObject, o._ox, o._oy,
		    o._oVar4 == 1 ? "opened" : o._oVar4 == 2 ? "blocked" : "closed", nChanged);
		gpEngine->Log(szLine);
		SetOffTraps(*pLevel, *pUsed, DungeonLevel(nLevel));
		return 1;
	}
	}
	if (pUsed->bUsed)
		return 1;
	if (o._otype == OBJ_BOOK2R && !IsSetLevel(nLevel)) {
		/* OperateSChambBk, level 6's Mythical Book: the way to the Chamber of Bone opens (ObjChangeMapResync over the
		 * book's range); the quest and its text are darkening_quests.cpp's. Once a game: the book stays to be read. */
		int nFirstX, nFirstY;
		const int nChanged = UseLever(*pLevel, *pUsed, nLevel, &nFirstX, &nFirstY, OperateSChambBk, 1);
		pUsed->bUsed = true;
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: read, %d squares changed (the first at %d,%d)", pOperate->szObject, o._ox, o._oy,
		    nChanged, nFirstX, nFirstY);
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_BOOK2L && nLevel != SET_LEVEL + SL_BONECHAMB) {   /* the lair's Book of Vileness: what it opens is darkening_quests.cpp's (LairEvent) */
		gpEngine->ObjectSetMode(2, 0);
		return 1;
	}
	if (o._otype == OBJ_BOOK2L && nLevel == SET_LEVEL + SL_BONECHAMB) {
		/* OperateBook in the Chamber of Bone, the Ancient Tome: Guardian learnt, one level up (to 15 at most), "Arcane
		 * knowledge gained!" (InitDiabloMsg EMSG_BONECHAMB), once a character: darkening_quests.cpp marks the quest done
		 * and var2 1 on its first read (the object event before this), and this sets var2 2. Not done: the Guardian
		 * Diablo's book casts beside it (AddMissile MIS_GUARDIAN), the book's frame. */
		pUsed->bUsed = true;
		gpEngine->ObjectSetMode(2, 0);
		const int nVar2 = DarkeningQuestVar2(pOperate->nUserId, pOperate->nDifficulty, Q_SCHAMB);
		if (nVar2 == 1) {
			ShrineSpellUp(SPL_GUARDIAN, 1);
			if (gpEngine->nSize >= (int)(offsetof(IblisEngine, UserMessage) + sizeof(void *)) && gpEngine->UserMessage) {
				char szKey[32];
				snprintf(szKey, sizeof(szKey), "darkening:msg:%d", EMSG_BONECHAMB);
				gpEngine->UserMessage(szKey);
			}
			DarkeningQuestSetVar2(pOperate->nUserId, pOperate->nDifficulty, Q_SCHAMB, 2);
		}
		const int nGuardian = SpellSkill(SPL_GUARDIAN);
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: the Ancient Tome read (var2 %d), Guardian at level %d", pOperate->szObject, o._ox, o._oy, nVar2,
		    nGuardian >= 0 ? gpEngine->ItemUserSkillLevel(nGuardian) : -1);
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_BLOODBOOK) {   /* OperateBookLever: no squares for this book; darkening_quests.cpp's quest, text, stones */
		gpEngine->ObjectSetMode(2, 1);
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: read", pOperate->szObject, o._ox, o._oy);
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_PEDISTAL) {
		const int nVar2 = DarkeningQuestVar2(pOperate->nUserId, pOperate->nDifficulty, Q_BLOOD);
		gnPedestalStones = nVar2 > 0 ? (nVar2 >> 4) & 3 : 0;
		const int nWas = o._oVar6;
		int nFirstX = -1, nFirstY = -1, nChanged = 0;
		if (gnPedestalStones > nWas)
			nChanged = UseLever(*pLevel, *pUsed, nLevel, &nFirstX, &nFirstY, OperatePedistalTo, o._oVar6 < 3);
		else
			gpEngine->ObjectSetMode(0, 1);
		if (o._oVar6 >= 3)
			pUsed->bUsed = true;
		else if (nChanged)
			gpEngine->ObjectSetMode(0, 1);   /* it waits for the next stone */
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: stones %d (were %d), %d squares changed (the first at %d,%d)", pOperate->szObject, o._ox,
		    o._oy, o._oVar6, nWas, nChanged, nFirstX, nFirstY);
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_BLINDBOOK || o._otype == OBJ_STEELTOME) {
		/* OperateBookLever: the halls open (the Steel Tome's: the Warlord's hall, Warlord over Warlord2) (ObjChangeMap over the book's range, pdungeon's Blind1 over Blind2); the quest,
		 * its text and the Optic Amulet are darkening_quests.cpp's (the object event before this). Once a game: the book
		 * stays to be read again (its text each time). */
		int nFirstX, nFirstY;
		const int nChanged = UseLever(*pLevel, *pUsed, nLevel, &nFirstX, &nFirstY, OperateBookLever, 1);
		pUsed->bUsed = true;
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: read, %d squares changed (the first at %d,%d)", pOperate->szObject, o._ox, o._oy,
		    nChanged, nFirstX, nFirstY);
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_LEVER || o._otype == OBJ_SWITCHSKL) {
		int nFirstX, nFirstY;
		const int nChanged = UseLever(*pLevel, *pUsed, nLevel, &nFirstX, &nFirstY);
		pUsed->bUsed = true;
		snprintf(szLine, sizeof(szLine), "%s at %d,%d (group %d): thrown, %d squares changed (the first at %d,%d)", pOperate->szObject, o._ox, o._oy,
		    o._oVar8, nChanged, nFirstX, nFirstY);
		gpEngine->Log(szLine);
		SetOffTraps(*pLevel, *pUsed, DungeonLevel(nLevel));
		return 1;
	}
	if (o._otype == OBJ_BLOODFTN || o._otype == OBJ_PURIFYINGFTN) {
		/* OperateFountains: the Fountain of Blood gives a point of life and the Purifying Spring a point of mana, each
		 * use, while the player is below his most; both stay to be used again (the fountain's sound either way) */
		const bool bLife = o._otype == OBJ_BLOODFTN;
		int nLife = 0, nMaxLife = 0, nMana = 0, nMaxMana = 0;
		gpEngine->ItemUserLife(&nLife, &nMaxLife, &nMana, &nMaxMana);
		const bool bApplied = bLife ? nLife < nMaxLife : nMana < nMaxMana;
		if (bApplied)
			gpEngine->ItemUserHeal(bLife ? 1 : 0, bLife ? 0 : 1);
		PlaySfxLoc(LS_FOUNTAIN, o._ox, o._oy);
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: %s", pOperate->szObject, o._ox, o._oy,
		    bApplied ? (bLife ? "a point of life" : "a point of mana") : "nothing (already full)");
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_STORYBOOK) {
		/* OperateStoryBook: read as often as the player likes, shown open from then on (_oAnimFrame = _oVar4: the packed
		 * art's opened mode, a frame on); its text (_oVar2) and Na-Krul's tomes are darkening_quests.cpp's (the object
		 * event before this) */
		PlaySfxLoc(IS_ISCROL, o._ox, o._oy);
		gpEngine->ObjectSetMode(2, 1);
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: read (text %d, tome %d)", pOperate->szObject, o._ox, o._oy, o._oVar2, o._oVar8);
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_MUSHPATCH && DarkeningQuestVar1(pOperate->nUserId, pOperate->nDifficulty, Q_MUSHROOM) != 3) {
		/* OperateMushPatch: shut until Adria has the Fungal Tome (darkening_quests.cpp sets var1 3 in the object event
		 * before this, and plays the player's line 13 while shut) */
		gpEngine->ObjectSetMode(0, 1);
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: shut (the Black Mushroom var1 not 3)", pOperate->szObject, o._ox, o._oy);
		gpEngine->Log(szLine);
		return 1;
	}
	if (o._otype == OBJ_SIGNCHEST && DarkeningQuestVar1(pOperate->nUserId, pOperate->nDifficulty, Q_LTBANNER) != 2) {
		/* OperateInnSignChest: shut until Snotspill has spoken (Ogden's Sign var1 2); the player's line 24 is
		 * darkening_quests.cpp's (the object event before this) */
		gpEngine->ObjectSetMode(0, 1);
		snprintf(szLine, sizeof(szLine), "%s at %d,%d: shut (Ogden's Sign var1 not 2)", pOperate->szObject, o._ox, o._oy);
		gpEngine->Log(szLine);
		return 1;
	}
	pUsed->bUsed = true;
	gbMaxPlayers = 1;
	currlevel = DungeonLevel(nLevel);
	const int nDlvl = DungeonLevel(nLevel);   /* items and shrines are of the dungeon level (a set level's, its quest's) */
	switch (o._otype) {
	case OBJ_BARREL:
	case OBJ_BARRELEX:   /* BreakBarrel, broken at the first blow */
		if (o._otype == OBJ_BARRELEX) {
#ifdef HELLFIRE
			if (currlevel >= 21 && currlevel <= 24)
				PlaySfxLoc(IS_POPPOP3, o._ox, o._oy);
			else if (currlevel >= 17 && currlevel <= 20)
				PlaySfxLoc(IS_POPPOP8, o._ox, o._oy);
			else
#endif
				PlaySfxLoc(IS_BARLFIRE, o._ox, o._oy);
		} else {
#ifdef HELLFIRE
			if (currlevel >= 21 && currlevel <= 24)
				PlaySfxLoc(IS_POPPOP2, o._ox, o._oy);
			else if (currlevel >= 17 && currlevel <= 20)
				PlaySfxLoc(IS_POPPOP5, o._ox, o._oy);
			else
#endif
				PlaySfxLoc(IS_BARREL, o._ox, o._oy);
		}
		SetRndSeed(o._oRndSeed);
		if (o._otype == OBJ_BARREL && o._oVar2 <= 1) {
			if (o._oVar3 == 0)
				ObjectUseful(nDlvl);
			else
				ObjectItem(nDlvl, pOperate->nDifficulty, FALSE);
		}
		if (o._otype == OBJ_BARREL && o._oVar2 >= 8 && pUsed->szSkeleton)
			gpEngine->ObjectSpawnMonster(pUsed->szSkeleton);
		break;
	case OBJ_CHEST1: case OBJ_CHEST2: case OBJ_CHEST3:
	case OBJ_TCHEST1: case OBJ_TCHEST2: case OBJ_TCHEST3:   /* OperateChest, not a set level */
		PlaySfxLoc(IS_CHEST, o._ox, o._oy);
		SetRndSeed(o._oRndSeed);
		for (int j = 0; j < o._oVar1; j++) {
			if (o._oVar2 != 0)
				ObjectItem(nDlvl, pOperate->nDifficulty, FALSE);
			else
				ObjectUseful(nDlvl);
		}
		break;
	case OBJ_MUSHPATCH: {   /* OperateMushPatch, var1 3: opened, the Black Mushroom beside it (SpawnQuestItem(IDI_MUSHROOM)) */
		PlaySfxLoc(IS_CHEST, o._ox, o._oy);
		IblisMonsterDrop tDrop = {};
		tDrop.nSize = sizeof(tDrop);
		tDrop.nDifficulty = pOperate->nDifficulty;
		tDrop.szItem = ItemCode(IDI_MUSHROOM);
		tDrop.nItemLevel = nDlvl;
		if (!tDrop.szItem || !gpEngine->ObjectDrop(&tDrop))
			gpEngine->Log("  the Black Mushroom could not be made");
		break;
	}
	case OBJ_SIGNCHEST: {   /* OperateInnSignChest, var1 2: opened, the Tavern Sign beside it (SpawnQuestItem(IDI_BANNER)) */
		PlaySfxLoc(IS_CHEST, o._ox, o._oy);
		IblisMonsterDrop tDrop = {};
		tDrop.nSize = sizeof(tDrop);
		tDrop.nDifficulty = pOperate->nDifficulty;
		tDrop.szItem = ItemCode(IDI_BANNER);
		tDrop.nItemLevel = nDlvl;
		if (!tDrop.szItem || !gpEngine->ObjectDrop(&tDrop))
			gpEngine->Log("  the Tavern Sign could not be made");
		break;
	}
	case OBJ_SARC:   /* OperateSarc */
		PlaySfxLoc(IS_SARC, o._ox, o._oy);
		SetRndSeed(o._oRndSeed);
		if (o._oVar1 <= 2)
			ObjectItem(nDlvl, pOperate->nDifficulty, FALSE);
		if (o._oVar1 >= 8 && pUsed->szSkeleton)
			gpEngine->ObjectSpawnMonster(pUsed->szSkeleton);
		break;
	case OBJ_MURKYFTN: {   /* OperateFountains: Infravision on the player at twice the level type's number, once */
		PlaySfxLoc(LS_FOUNTAIN, o._ox, o._oy);
		const int nSkill = SpellSkill(SPL_INFRA);
		if (nSkill >= 0)
			gpEngine->UserCastSkill(nSkill, 2 * InitLevelType(nDlvl));
		break;
	}
	case OBJ_TEARFTN: {   /* OperateFountains: once, one of the four attributes down a point and another up a point */
		static const int kTearStats[4] = { STAT_D2_STR, STAT_D2_ENERGY, STAT_D2_DEX, STAT_D2_VIT };
		PlaySfxLoc(LS_FOUNTAIN, o._ox, o._oy);
		SetRndSeed(o._oRndSeed);
		int nPrev = -1, nAdd = -1, nCount = 0;
		while (nCount < 2) {
			const int nRnd = random_(0, 4);
			if (nRnd != nPrev) {
				gpEngine->UserAddStat(kTearStats[nRnd], nAdd);
				nPrev = nRnd;
				nAdd = 1;
				nCount++;
			}
		}
		break;
	}
	case OBJ_GOATSHRINE:
	case OBJ_CAULDRON:   /* OperateGoatShrine, OperateCauldron: a valid shrine drawn from the object's seed, then OperateShrine */
	case OBJ_SHRINEL:
	case OBJ_SHRINER: {
		const bool bDrawn = o._otype == OBJ_GOATSHRINE || o._otype == OBJ_CAULDRON;
		if (bDrawn) {
			currlevel = nDlvl;   /* FindValidShrine's shrinemin/shrinemax are by dungeon level */
			SetRndSeed(o._oRndSeed);
			o._oVar1 = FindValidShrine(0);
		}
		gnShrineLevelId = pOperate->nLevelId;
		gszShrineClass = pOperate->szUserClass ? pOperate->szUserClass : "";
		gnShrineX = o._ox;
		gnShrineY = o._oy;
		if (!UseShrine(o, nDlvl, pOperate->nDifficulty, pLevel->aPieces, pLevel->aObjects)) {
			pUsed->bUsed = false;
			snprintf(szLine, sizeof(szLine), "%s at %d,%d: shrine %d waits (AUDIT 2.1)", pOperate->szObject, nX, nY, o._oVar1);
			gpEngine->Log(szLine);
			return 0;
		}
		/* OperateShrine's sound: the one OperateObject passes (IS_MAGIC for a shrine, LS_GSHRINE, LS_CALDRON) */
		PlaySfxLoc(o._otype == OBJ_GOATSHRINE ? LS_GSHRINE : o._otype == OBJ_CAULDRON ? LS_CALDRON : IS_MAGIC, o._ox, o._oy);
		ShrineMessage(o._oVar1);
		break;
	}
	case OBJ_SKELBOOK:
	case OBJ_BOOKSTAND:   /* OperateSkelBook */
		PlaySfxLoc(IS_ISCROL, o._ox, o._oy);
		SetRndSeed(o._oRndSeed);
		if (random_(161, 5) != 0)
			ObjectTypeItem(nDlvl, pOperate->nDifficulty, FALSE, ITYPE_MISC, IMISC_SCROLL);
		else
			ObjectTypeItem(nDlvl, pOperate->nDifficulty, FALSE, ITYPE_MISC, IMISC_BOOK);
		break;
	case OBJ_BOOKCASEL:
	case OBJ_BOOKCASER:   /* OperateBookCase (Zhar's words when his bookcase is taken wait on the quests) */
		PlaySfxLoc(IS_ISCROL, o._ox, o._oy);
		SetRndSeed(o._oRndSeed);
		ObjectTypeItem(nDlvl, pOperate->nDifficulty, FALSE, ITYPE_MISC, IMISC_BOOK);
		break;
	case OBJ_DECAP:   /* OperateDecap */
		SetRndSeed(o._oRndSeed);
		ObjectItem(nDlvl, pOperate->nDifficulty, FALSE);
		break;
	case OBJ_ARMORSTAND: {   /* OperateArmorStand */
		SetRndSeed(o._oRndSeed);
		const BOOL bUniqueRnd = random_(0, 2);
		if (nDlvl <= 5)
			ObjectTypeItem(nDlvl, pOperate->nDifficulty, TRUE, ITYPE_LARMOR, IMISC_NONE);
		else if (nDlvl <= 9)
			ObjectTypeItem(nDlvl, pOperate->nDifficulty, bUniqueRnd, ITYPE_MARMOR, IMISC_NONE);
		else if (nDlvl <= 12)
			ObjectTypeItem(nDlvl, pOperate->nDifficulty, FALSE, ITYPE_HARMOR, IMISC_NONE);
		else
			ObjectTypeItem(nDlvl, pOperate->nDifficulty, TRUE, ITYPE_HARMOR, IMISC_NONE);
		break;
	}
	case OBJ_LAZSTAND: {   /* OperateLazStand: the Staff of Lazarus beside it (SpawnQuestItem IDI_LAZSTAFF) */
		IblisMonsterDrop tDrop = {};
		tDrop.nSize = sizeof(tDrop);
		tDrop.nDifficulty = pOperate->nDifficulty;
		tDrop.szItem = ItemCode(IDI_LAZSTAFF);
		tDrop.nItemLevel = nDlvl;
		DropAtObject(tDrop, IDI_LAZSTAFF);
		break;
	}
	case OBJ_WEAPONRACK: {   /* OperateWeaponRack: a sword, axe, bow or mace; only good below the cathedral */
		SetRndSeed(o._oRndSeed);
		const int nType = random_(0, 4) + ITYPE_SWORD;
		ObjectTypeItem(nDlvl, pOperate->nDifficulty, InitLevelType(nDlvl) > 1, nType, IMISC_NONE);
		break;
	}
	default:
		pUsed->bUsed = false;
		return 0;   // its own use waits (doors, levers, shrines, books, quests: AUDIT 2.1 step 4)
	}
	gpEngine->ObjectSetMode(1, 0);
	SetOffTraps(*pLevel, *pUsed, nDlvl);
	/* BreakBarrel's exploding barrel: fire, 8 to 16 to each player and 1 to 4 to each monster on the squares around it
	 * (PlayerMHit, MonsterTrapHit with Fire Bolt's element), and every exploding barrel there breaks too (Iblis-Engine
	 * 0331's ObjectBurst, within 3 sub-tiles; each runs this again). Diablo rolls to hit, ObjectBurst doesn't. */
	if (o._otype == OBJ_BARRELEX && gpEngine->nSize >= (int)(offsetof(IblisEngine, ObjectBurst) + sizeof(void *)) && gpEngine->ObjectBurst)
		gpEngine->ObjectBurst(3, 8, 16, 1, 4, "fire");
	snprintf(szLine, sizeof(szLine), "%s at %d,%d used as Diablo's (var1 %d, var2 %d, var3 %d)%s", pOperate->szObject, nX, nY,
	    o._oVar1, o._oVar2, o._oVar3, pUsed->szSkeleton ? ", a skeleton kept" : "");
	gpEngine->Log(szLine);
	return 1;
}

/* ---- the automap (Iblis-Engine 0309, "automap.draw"): Diablo's map in place of Diablo II's ----
 * Devilution's automap.cpp (DrawAutomapTile, DrawAutomapPlr, GetAutomapType, SetAutomapView, the drawing loop's
 * placement) and lighting.cpp's DoVision, run on the level as the engine keeps it (its pieces and SOL, and the
 * megatiles Dungeon gave it). It runs on the client's thread, so it reads nothing this library's level code keeps,
 * which the server's thread may be changing. Each level keeps its own explored squares, kept between games in the
 * character's own file (AutomapSave below). See ../CHANGES.md. */
#define MAPFLAG_TYPE 0x000F
#define MAPFLAG_VERTDOOR 0x01
#define MAPFLAG_HORZDOOR 0x02
#define MAPFLAG_VERTARCH 0x04
#define MAPFLAG_HORZARCH 0x08
#define MAPFLAG_VERTGRATE 0x10
#define MAPFLAG_HORZGRATE 0x20
#define MAPFLAG_DIRT 0x40
#define MAPFLAG_STAIRS 0x80
#define AM_COLOR_PLAYER (PAL8_ORANGE + 1)
#define AM_COLOR_BRIGHT PAL8_YELLOW
#define AM_COLOR_DIM (PAL16_YELLOW + 8)
extern BYTE RadiusAdj[23];   // lighting_vision.cpp

struct AutomapLevel {
	WORD aType[512];               // automaptype, from the tileset's AMP
	BYTE aView[RIVER_MEGA][RIVER_MEGA];      // automapview; the River of Flame has more than Diablo's 40 by 40 (the save keeps those 40)
};
static std::map<unsigned long long, AutomapLevel> &AutomapLevels()
{
	static std::map<unsigned long long, AutomapLevel> aLevels;
	return aLevels;
}
/* The maps kept between games (owner, 2026-12-15: "save the auto map"), as Diablo keeps each level's automapview with
 * the level (loadsave.cpp SaveLevel): the explored squares of every level the character has seen, in
 * "<save folder><name>.iblis-darkening.automap" beside his save (Iblis-Engine 0385's ClientCharacterFile). Each
 * level is kept under its level id and the game's seed (the town under seed 0), so another world's levels aren't
 * taken for these. Written a few seconds after new squares are seen and on going to another level; read when the
 * character is first seen. "D1AM", version 1, a count, then per level its key (8 bytes) and 200 bytes of bits. */
struct AutomapSave {
	std::string sPath;
	std::map<unsigned long long, std::vector<BYTE>> aLoaded;   /* read from the file, by key */
	bool bDirty = false;
	DWORD nLastSave = 0;
	unsigned long long nLastKey = 0;
};
static AutomapSave &AmSave()
{
	static AutomapSave tSave;
	return tSave;
}
static void AmPack(const AutomapLevel &tAm, std::vector<BYTE> &aBits)
{
	aBits.assign(DMAXX * DMAXY / 8, 0);
	for (int i = 0; i < DMAXX * DMAXY; i++)
		if (tAm.aView[i / DMAXY][i % DMAXY])
			aBits[i >> 3] |= (BYTE)(1 << (i & 7));
}
/* the character's file: read again when it is another character's (the maps of the one before are dropped) */
static void AmSaveCharacter()
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, ClientCharacterFile) + sizeof(void *)) || !gpEngine->ClientCharacterFile)
		return;
	char szPath[MAX_PATH];
	if (!gpEngine->ClientCharacterFile("iblis-darkening.automap", szPath, sizeof(szPath)) || AmSave().sPath == szPath)
		return;
	AutomapSave &t = AmSave();
	t.sPath = szPath;
	t.aLoaded.clear();
	t.bDirty = false;
	t.nLastKey = 0;
	AutomapLevels().clear();
	HANDLE hFile = CreateFileA(szPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return;
	std::vector<BYTE> aData(GetFileSize(hFile, NULL));
	DWORD nRead = 0;
	if (!aData.empty())
		ReadFile(hFile, aData.data(), (DWORD)aData.size(), &nRead, NULL);
	CloseHandle(hFile);
	const size_t nEntry = 8 + DMAXX * DMAXY / 8;
	if (nRead < 12 || memcmp(aData.data(), "D1AM", 4) != 0 || aData[4] != 1)
		return;
	DWORD nCount;
	memcpy(&nCount, aData.data() + 8, 4);
	for (DWORD i = 0; i < nCount && 12 + (i + 1) * nEntry <= nRead; i++) {
		const BYTE *p = aData.data() + 12 + i * nEntry;
		unsigned long long nKey;
		memcpy(&nKey, p, 8);
		t.aLoaded[nKey].assign(p + 8, p + nEntry);
	}
}
/* a level's map made: what the file kept for it */
static void AmSaveApply(unsigned long long nKey, AutomapLevel &tAm)
{
	const auto it = AmSave().aLoaded.find(nKey);
	if (it == AmSave().aLoaded.end() || it->second.size() < DMAXX * DMAXY / 8)
		return;
	for (int i = 0; i < DMAXX * DMAXY; i++)
		if (it->second[i >> 3] & (1 << (i & 7)))
			tAm.aView[i / DMAXY][i % DMAXY] = TRUE;
}
static void AmSaveWrite()
{
	AutomapSave &t = AmSave();
	t.bDirty = false;
	t.nLastSave = GetTickCount();
	if (t.sPath.empty())
		return;
	for (const auto &tLevel : AutomapLevels())
		AmPack(tLevel.second, t.aLoaded[tLevel.first]);
	std::vector<BYTE> aData(12);
	memcpy(aData.data(), "D1AM", 4);
	aData[4] = 1;
	const DWORD nCount = (DWORD)t.aLoaded.size();
	memcpy(aData.data() + 8, &nCount, 4);
	for (const auto &tLevel : t.aLoaded) {
		const BYTE *pKey = (const BYTE *)&tLevel.first;
		aData.insert(aData.end(), pKey, pKey + 8);
		aData.insert(aData.end(), tLevel.second.begin(), tLevel.second.end());
	}
	const std::string sTemp = t.sPath + ".new";
	HANDLE hFile = CreateFileA(sTemp.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
		return;
	DWORD nWritten = 0;
	WriteFile(hFile, aData.data(), (DWORD)aData.size(), &nWritten, NULL);
	CloseHandle(hFile);
	if (nWritten == aData.size())
		MoveFileExA(sTemp.c_str(), t.sPath.c_str(), MOVEFILE_REPLACE_EXISTING);
}
/* after each look: written on going to another level, and 5 seconds after new squares were seen */
static void AmSaveTick(unsigned long long nKey)
{
	AutomapSave &t = AmSave();
	if (nKey != t.nLastKey) {
		if (t.bDirty)
			AmSaveWrite();
		t.nLastKey = nKey;
	}
	if (t.bDirty && GetTickCount() - t.nLastSave > 5000)
		AmSaveWrite();
}

struct AutomapDraw {
	const IblisAutomap *pMap;
	AutomapLevel *pAm;
	int nLine64, nLine32, nLine16, nLine8, nLine4;
	const WORD *pGrid;   /* Old Tristram: its automap tile ids, [x * DMAXY + y] (DevilutionX's town map); null in a dungeon */
	int nOrigin;         /* the square of the map's first tile: 16 in a dungeon (Diablo's), 8 in the town (DevilutionX's) */
};

static int AmMost(const AutomapDraw &d)   /* megatiles each way: Diablo's 40, more on the River of Flame */
{
	return d.pGrid || d.pMap->nMegaWidth < DMAXX ? DMAXX : d.pMap->nMegaWidth;
}
static WORD AmType(const AutomapDraw &d, int x, int y, BOOL view)
{
	WORD rv, flags;
	const int nMost = AmMost(d);
	if (view && x == -1 && y >= 0 && y < nMost && d.pAm->aView[0][y])
		return (AmType(d, 0, y, FALSE) & (MAPFLAG_DIRT << 8)) ? 0 : MAPFLAG_DIRT << 8;
	if (view && y == -1 && x >= 0 && x < nMost && d.pAm->aView[x][0])
		return (AmType(d, x, 0, FALSE) & (MAPFLAG_DIRT << 8)) ? 0 : MAPFLAG_DIRT << 8;
	if (x < 0 || x >= nMost || y < 0 || y >= nMost)
		return 0;
	if (!d.pAm->aView[x][y] && view)
		return 0;
	if (d.pGrid)
		rv = d.pGrid[x * DMAXY + y] < 512 ? d.pAm->aType[d.pGrid[x * DMAXY + y]] : 0;
	else if (x >= d.pMap->nMegaWidth || y >= d.pMap->nMegaHeight)
		return 0;
	else
		rv = d.pAm->aType[d.pMap->pMegatiles[x * d.pMap->nMegaHeight + y]];
	if (rv == 7) {
		flags = AmType(d, x - 1, y, FALSE) >> 8;
		if (flags & MAPFLAG_HORZARCH) {
			flags = AmType(d, x, y - 1, FALSE) >> 8;
			if (flags & MAPFLAG_VERTARCH)
				rv = 1;
		}
	}
	return rv;
}

static void AmSetView(const AutomapDraw &d, int x, int y)
{
	BYTE (*view)[RIVER_MEGA] = d.pAm->aView;
	const int nMost = AmMost(d);
	const int xx = (x - d.nOrigin) >> 1, yy = (y - d.nOrigin) >> 1;
	if (xx < 0 || xx >= nMost || yy < 0 || yy >= nMost)
		return;
	if (!view[xx][yy])
		AmSave().bDirty = true;
	view[xx][yy] = TRUE;
	const WORD maptype = AmType(d, xx, yy, FALSE), solid = maptype & 0x4000;
	/* devilution's SetAutomapView; a neighbour past the map's edge is skipped */
	const auto Mark = [&](int ax, int ay) {
		if (ax >= 0 && ay >= 0 && ax < nMost && ay < nMost) {
			if (!view[ax][ay])
				AmSave().bDirty = true;
			view[ax][ay] = TRUE;
		}
	};
	switch (maptype & MAPFLAG_TYPE) {
	case 2:
		if (solid) { if (AmType(d, xx, yy + 1, FALSE) == 0x4007) Mark(xx, yy + 1); }
		else if (AmType(d, xx - 1, yy, FALSE) & 0x4000) Mark(xx - 1, yy);
		break;
	case 3:
		if (solid) { if (AmType(d, xx + 1, yy, FALSE) == 0x4007) Mark(xx + 1, yy); }
		else if (AmType(d, xx, yy - 1, FALSE) & 0x4000) Mark(xx, yy - 1);
		break;
	case 4:
		if (solid) {
			if (AmType(d, xx, yy + 1, FALSE) == 0x4007) Mark(xx, yy + 1);
			if (AmType(d, xx + 1, yy, FALSE) == 0x4007) Mark(xx + 1, yy);
		} else {
			if (AmType(d, xx - 1, yy, FALSE) & 0x4000) Mark(xx - 1, yy);
			if (AmType(d, xx, yy - 1, FALSE) & 0x4000) Mark(xx, yy - 1);
			if (AmType(d, xx - 1, yy - 1, FALSE) & 0x4000) Mark(xx - 1, yy - 1);
		}
		break;
	case 5:
		if (solid) {
			if (AmType(d, xx, yy - 1, FALSE) & 0x4000) Mark(xx, yy - 1);
			if (AmType(d, xx, yy + 1, FALSE) == 0x4007) Mark(xx, yy + 1);
		} else if (AmType(d, xx - 1, yy, FALSE) & 0x4000) Mark(xx - 1, yy);
		break;
	case 6:
		if (solid) {
			if (AmType(d, xx - 1, yy, FALSE) & 0x4000) Mark(xx - 1, yy);
			if (AmType(d, xx + 1, yy, FALSE) == 0x4007) Mark(xx + 1, yy);
		} else if (AmType(d, xx, yy - 1, FALSE) & 0x4000) Mark(xx, yy - 1);
		break;
	}
}

/* lighting.cpp's DoVision for the automap only (doautomap), on the level's pieces and SOL */
static void AmVision(const AutomapDraw &d, int nXPos, int nYPos, int nRadius)
{
	const IblisAutomap *m = d.pMap;
	const auto Block = [&](int x, int y) -> bool {   /* nBlockTable[dPiece[x][y]]: the square's SOL, bit 2 */
		if (x < 0 || y < 0 || x >= m->nWidth || y >= m->nHeight)
			return true;
		return m->pPillars[x + m->nWidth * y] != 0xFFFF && (m->pSol[x + m->nWidth * y] & 2);
	};
	if (nXPos >= 0 && nXPos < m->nWidth && nYPos >= 0 && nYPos < m->nHeight)
		AmSetView(d, nXPos, nYPos);
	for (int v = 0; v < 4; v++) {
		for (int j = 0; j < 23; j++) {
			bool bBlocker = false;
			const int nLineLen = 2 * (nRadius - RadiusAdj[j]);
			for (int k = 0; k < nLineLen && !bBlocker; k += 2) {
				int x1adj = 0, x2adj = 0, y1adj = 0, y2adj = 0, nCrawlX = 0, nCrawlY = 0;
				const bool bBoth = vCrawlTable[j][k] > 0 && vCrawlTable[j][k + 1] > 0;
				switch (v) {
				case 0: nCrawlX = nXPos + vCrawlTable[j][k]; nCrawlY = nYPos + vCrawlTable[j][k + 1]; if (bBoth) { x1adj = -1; y2adj = -1; } break;
				case 1: nCrawlX = nXPos - vCrawlTable[j][k]; nCrawlY = nYPos - vCrawlTable[j][k + 1]; if (bBoth) { y1adj = 1; x2adj = 1; } break;
				case 2: nCrawlX = nXPos + vCrawlTable[j][k]; nCrawlY = nYPos - vCrawlTable[j][k + 1]; if (bBoth) { x1adj = -1; y2adj = 1; } break;
				case 3: nCrawlX = nXPos - vCrawlTable[j][k]; nCrawlY = nYPos + vCrawlTable[j][k + 1]; if (bBoth) { y1adj = -1; x2adj = 1; } break;
				}
				if (nCrawlX >= 0 && nCrawlX < m->nWidth && nCrawlY >= 0 && nCrawlY < m->nHeight) {
					bBlocker = Block(nCrawlX, nCrawlY);
					if (!Block(x1adj + nCrawlX, y1adj + nCrawlY) || !Block(x2adj + nCrawlX, y2adj + nCrawlY))
						AmSetView(d, nCrawlX, nCrawlY);
				}
			}
		}
	}
}

/* lighting.cpp's DoVision for BFLAG_LIT only (Iblis-Engine 0397: what a player sees, where the engine draws monsters):
 * the viewer's square and each square the crawl reaches, its blocker included, unless both its neighbours toward the
 * viewer block (the same crawl as AmVision) */
static void LitVision(const IblisAutomap *m, int nXPos, int nYPos, int nRadius)
{
	const auto Block = [&](int x, int y) -> bool {   /* nBlockTable[dPiece[x][y]]: the square's SOL, bit 2 */
		if (x < 0 || y < 0 || x >= m->nWidth || y >= m->nHeight)
			return true;
		return m->pPillars[x + m->nWidth * y] != 0xFFFF && (m->pSol[x + m->nWidth * y] & 2);
	};
	const auto Lit = [&](int x, int y) {
		if (x >= 0 && y >= 0 && x < m->nWidth && y < m->nHeight)
			m->pSeen[x + m->nWidth * y] = 1;
	};
	Lit(nXPos, nYPos);
	for (int v = 0; v < 4; v++) {
		for (int j = 0; j < 23; j++) {
			bool bBlocker = false;
			const int nLineLen = 2 * (nRadius - RadiusAdj[j]);
			for (int k = 0; k < nLineLen && !bBlocker; k += 2) {
				int x1adj = 0, x2adj = 0, y1adj = 0, y2adj = 0, nCrawlX = 0, nCrawlY = 0;
				const bool bBoth = vCrawlTable[j][k] > 0 && vCrawlTable[j][k + 1] > 0;
				switch (v) {
				case 0: nCrawlX = nXPos + vCrawlTable[j][k]; nCrawlY = nYPos + vCrawlTable[j][k + 1]; if (bBoth) { x1adj = -1; y2adj = -1; } break;
				case 1: nCrawlX = nXPos - vCrawlTable[j][k]; nCrawlY = nYPos - vCrawlTable[j][k + 1]; if (bBoth) { y1adj = 1; x2adj = 1; } break;
				case 2: nCrawlX = nXPos + vCrawlTable[j][k]; nCrawlY = nYPos - vCrawlTable[j][k + 1]; if (bBoth) { x1adj = -1; y2adj = 1; } break;
				case 3: nCrawlX = nXPos - vCrawlTable[j][k]; nCrawlY = nYPos + vCrawlTable[j][k + 1]; if (bBoth) { y1adj = -1; x2adj = 1; } break;
				}
				if (nCrawlX >= 0 && nCrawlX < m->nWidth && nCrawlY >= 0 && nCrawlY < m->nHeight) {
					bBlocker = Block(nCrawlX, nCrawlY);
					if (!Block(x1adj + nCrawlX, y1adj + nCrawlY) || !Block(x2adj + nCrawlX, y2adj + nCrawlY))
						Lit(nCrawlX, nCrawlY);
				}
			}
		}
	}
}

/* Old Tristram's map shapes past Diablo's own (DevilutionX automap.cpp: DrawBridge, DrawRiver..., DrawCaveLeftCorner,
 * DrawCaveRightCorner and CaveBottomCorner's dot), at Diablo's scale: a quarter tile across is AmLine8, down AmLine4.
 * The river and the bridge are DevilutionX's item colour, Diablo's PAL8_BLUE + 1. */
#define AM_COLOR_ITEM (PAL8_BLUE + 1)
#define AMT_BRIDGE 13
#define AMT_RIVER 14
#define AMT_RIVER_CORNER_EAST 15
#define AMT_RIVER_CORNER_NORTH 16
#define AMT_RIVER_CORNER_SOUTH 17
#define AMT_RIVER_CORNER_WEST 18
#define AMT_RIVER_FORK_IN 19
#define AMT_RIVER_FORK_OUT 20
#define AMT_RIVER_LEFT_IN 21
#define AMT_RIVER_LEFT_OUT 22
#define AMT_RIVER_RIGHT_IN 23
#define AMT_RIVER_RIGHT_OUT 24
#define AMT_CAVE_LEFT_CORNER 27
#define AMT_CAVE_RIGHT_CORNER 28
#define AMT_CAVE_BOTTOM_CORNER 29
static void AmTownShape(const AutomapDraw &d, int sx, int sy, int nType)
{
	const IblisAutomap *m = d.pMap;
	/* DevilutionX's AmOffset steps: width in eighths of a tile (1 a quarter, 2 a half, 3 three quarters, 4 a whole),
	 * height the same */
	const auto P = [&](int w, int h, int col) { m->SetPixel(sx + w * d.nLine8, sy + h * d.nLine4, col); };
	const int c = AM_COLOR_ITEM;
	switch (nType) {
	case AMT_BRIDGE:
		P(0, 0, c); P(1, -1, c); P(1, 1, c); P(2, 0, c); P(2, 2, c); P(3, 1, c);
		break;
	case AMT_RIVER: case AMT_RIVER_RIGHT_IN:
		P(-2, 2, c); P(-1, 1, c); P(-1, 3, c); P(0, 0, c); P(0, 2, c); P(0, 4, c);
		if (nType == AMT_RIVER) P(1, -1, c);
		P(1, 1, c); P(1, 3, c); P(2, 0, c); P(2, 2, c); P(3, 1, c);
		break;
	case AMT_RIVER_CORNER_SOUTH:
		P(0, 4, c);
		break;
	case AMT_RIVER_CORNER_NORTH:
		P(-1, -1, c); P(0, -2, c); P(1, -1, c);
		break;
	case AMT_RIVER_CORNER_WEST:
		P(-3, 1, c); P(-2, 0, c);
		break;
	case AMT_RIVER_CORNER_EAST:
		P(2, 0, c); P(2, 2, c); P(3, 1, c);
		break;
	case AMT_RIVER_LEFT_OUT:
		P(-3, 1, c); P(-2, 0, c); P(-2, 2, c); P(-1, 1, c); P(-1, 3, c); P(0, 0, c); P(0, 2, c);
		P(1, -1, c); P(1, 1, c); P(1, 3, c); P(2, 0, c); P(2, 2, c); P(3, 1, c);
		break;
	case AMT_RIVER_LEFT_IN:
		P(-2, 0, c); P(-2, 2, c); P(-1, -1, c); P(-1, 1, c); P(-1, 3, c); P(0, -2, c); P(0, 0, c); P(0, 2, c); P(0, 4, c);
		P(1, -1, c); P(1, 1, c); P(1, 3, c);
		break;
	case AMT_RIVER_RIGHT_OUT:
		P(-1, 1, c); P(-1, 3, c); P(0, 0, c); P(0, 2, c); P(0, 4, c); P(1, -1, c); P(1, 1, c); P(1, 3, c);
		P(2, 0, c); P(2, 2, c); P(3, 1, c);
		break;
	case AMT_RIVER_FORK_IN:
		P(-2, 0, c); P(-2, 2, c); P(-1, -1, c); P(-1, 1, c); P(-1, 4, c); P(0, -2, c); P(0, 0, c); P(0, 2, c); P(0, 4, c);
		P(1, -1, c); P(1, 1, c); P(1, 3, c); P(2, 0, c); P(2, 2, c); P(3, 1, c);
		break;
	case AMT_RIVER_FORK_OUT:
		P(-3, 1, c); P(-2, 0, c); P(-2, 2, c); P(-1, 3, c); P(0, 4, c); P(1, 3, c);
		break;
	case AMT_CAVE_LEFT_CORNER:   /* DrawMapLineSE and NE from (-3/4, -1/4) and (-3/4, +1/4), half a tile long */
		m->DrawLine(sx - 3 * d.nLine8, sy - d.nLine4, sx - 2 * d.nLine8, sy, AM_COLOR_DIM);
		m->DrawLine(sx - 3 * d.nLine8, sy + d.nLine4, sx - 2 * d.nLine8, sy, AM_COLOR_DIM);
		break;
	case AMT_CAVE_RIGHT_CORNER:  /* from (+1/2, 0), SE and NE, half a tile long */
		m->DrawLine(sx + 2 * d.nLine8, sy, sx + 3 * d.nLine8, sy + d.nLine4, AM_COLOR_DIM);
		m->DrawLine(sx + 2 * d.nLine8, sy, sx + 3 * d.nLine8, sy - d.nLine4, AM_COLOR_DIM);
		break;
	case AMT_CAVE_BOTTOM_CORNER:
		m->SetPixel(sx, sy + 4 * d.nLine4, AM_COLOR_DIM);
		break;
	}
}

static void AmTile(const AutomapDraw &d, int sx, int sy, WORD automap_type)
{
	const IblisAutomap *m = d.pMap;
	const int AmLine32 = d.nLine32, AmLine16 = d.nLine16, AmLine8 = d.nLine8, AmLine4 = d.nLine4;
	const auto DrawLine = [&](int a, int b, int c, int e, int col) { m->DrawLine(a, b, c, e, col); };
	const auto Pixel = [&](int a, int b, int col) { m->SetPixel(a, b, col); };
	BOOL do_vert = FALSE, do_horz = FALSE, do_cave_horz = FALSE, do_cave_vert = FALSE;
	int x1, y1, x2, y2;
	BYTE flags = automap_type >> 8;
	if (flags & MAPFLAG_DIRT) {
		Pixel(sx, sy, AM_COLOR_DIM);
		Pixel(sx - AmLine8, sy - AmLine4, AM_COLOR_DIM);
		Pixel(sx - AmLine8, sy + AmLine4, AM_COLOR_DIM);
		Pixel(sx + AmLine8, sy - AmLine4, AM_COLOR_DIM);
		Pixel(sx + AmLine8, sy + AmLine4, AM_COLOR_DIM);
		Pixel(sx - AmLine16, sy, AM_COLOR_DIM);
		Pixel(sx + AmLine16, sy, AM_COLOR_DIM);
		Pixel(sx, sy - AmLine8, AM_COLOR_DIM);
		Pixel(sx, sy + AmLine8, AM_COLOR_DIM);
		Pixel(sx + AmLine8 - AmLine32, sy + AmLine4, AM_COLOR_DIM);
		Pixel(sx - AmLine8 + AmLine32, sy + AmLine4, AM_COLOR_DIM);
		Pixel(sx - AmLine16, sy + AmLine8, AM_COLOR_DIM);
		Pixel(sx + AmLine16, sy + AmLine8, AM_COLOR_DIM);
		Pixel(sx - AmLine8, sy + AmLine16 - AmLine4, AM_COLOR_DIM);
		Pixel(sx + AmLine8, sy + AmLine16 - AmLine4, AM_COLOR_DIM);
		Pixel(sx, sy + AmLine16, AM_COLOR_DIM);
	}
	if (flags & MAPFLAG_STAIRS) {
		DrawLine(sx - AmLine8, sy - AmLine8 - AmLine4, sx + AmLine8 + AmLine16, sy + AmLine4, AM_COLOR_BRIGHT);
		DrawLine(sx - AmLine16, sy - AmLine8, sx + AmLine16, sy + AmLine8, AM_COLOR_BRIGHT);
		DrawLine(sx - AmLine16 - AmLine8, sy - AmLine4, sx + AmLine8, sy + AmLine8 + AmLine4, AM_COLOR_BRIGHT);
		DrawLine(sx - AmLine32, sy, sx, sy + AmLine16, AM_COLOR_BRIGHT);
	}
	/* the town's shapes past Diablo's 1 to 12 (DevilutionX's AutomapTile::Types): its river, bridge and corners */
	if (d.pGrid && (automap_type & 0xFF) >= 13) {
		AmTownShape(d, sx, sy, automap_type & 0xFF);
		return;
	}
	switch (automap_type & MAPFLAG_TYPE) {
	case 1:
		x1 = sx - AmLine16; y1 = sy - AmLine16; x2 = x1 + AmLine32; y2 = sy - AmLine8;
		DrawLine(sx, y1, x1, y2, AM_COLOR_DIM);
		DrawLine(sx, y1, x2, y2, AM_COLOR_DIM);
		DrawLine(sx, sy, x1, y2, AM_COLOR_DIM);
		DrawLine(sx, sy, x2, y2, AM_COLOR_DIM);
		break;
	case 2: case 5: do_vert = TRUE; break;
	case 3: case 6: do_horz = TRUE; break;
	case 4: do_vert = TRUE; do_horz = TRUE; break;
	case 8: do_vert = TRUE; do_cave_horz = TRUE; break;
	case 9: do_horz = TRUE; do_cave_vert = TRUE; break;
	case 10: do_cave_horz = TRUE; break;
	case 11: do_cave_vert = TRUE; break;
	case 12: do_cave_horz = TRUE; do_cave_vert = TRUE; break;
	}
	if (do_vert) {
		if (flags & MAPFLAG_VERTDOOR) {
			x1 = sx - AmLine32; x2 = sx - AmLine16; y1 = sy - AmLine16; y2 = sy - AmLine8;
			DrawLine(sx, y1, sx - AmLine8, y1 + AmLine4, AM_COLOR_DIM);
			DrawLine(x1, sy, x1 + AmLine8, sy - AmLine4, AM_COLOR_DIM);
			DrawLine(x2, y1, x1, y2, AM_COLOR_BRIGHT);
			DrawLine(x2, y1, sx, y2, AM_COLOR_BRIGHT);
			DrawLine(x2, sy, x1, y2, AM_COLOR_BRIGHT);
			DrawLine(x2, sy, sx, y2, AM_COLOR_BRIGHT);
		}
		if (flags & MAPFLAG_VERTGRATE) {
			DrawLine(sx - AmLine16, sy - AmLine8, sx - AmLine32, sy, AM_COLOR_DIM);
			flags |= MAPFLAG_VERTARCH;
		}
		if (flags & MAPFLAG_VERTARCH) {
			x1 = sx - AmLine16; y1 = sy - AmLine16; x2 = x1 + AmLine32; y2 = sy - AmLine8;
			DrawLine(sx, y1, x1, y2, AM_COLOR_DIM);
			DrawLine(sx, y1, x2, y2, AM_COLOR_DIM);
			DrawLine(sx, sy, x1, y2, AM_COLOR_DIM);
			DrawLine(sx, sy, x2, y2, AM_COLOR_DIM);
		}
		if ((flags & (MAPFLAG_VERTDOOR | MAPFLAG_VERTGRATE | MAPFLAG_VERTARCH)) == 0)
			DrawLine(sx, sy - AmLine16, sx - AmLine32, sy, AM_COLOR_DIM);
	}
	if (do_horz) {
		if (flags & MAPFLAG_HORZDOOR) {
			x1 = sx + AmLine16; x2 = sx + AmLine32; y1 = sy - AmLine16; y2 = sy - AmLine8;
			DrawLine(sx, y1, sx + AmLine8, y1 + AmLine4, AM_COLOR_DIM);
			DrawLine(x2, sy, x2 - AmLine8, sy - AmLine4, AM_COLOR_DIM);
			DrawLine(x1, y1, sx, y2, AM_COLOR_BRIGHT);
			DrawLine(x1, y1, x2, y2, AM_COLOR_BRIGHT);
			DrawLine(x1, sy, sx, y2, AM_COLOR_BRIGHT);
			DrawLine(x1, sy, x2, y2, AM_COLOR_BRIGHT);
		}
		if (flags & MAPFLAG_HORZGRATE) {
			DrawLine(sx + AmLine16, sy - AmLine8, sx + AmLine32, sy, AM_COLOR_DIM);
			flags |= MAPFLAG_HORZARCH;
		}
		if (flags & MAPFLAG_HORZARCH) {
			x1 = sx - AmLine16; y1 = sy - AmLine16; x2 = x1 + AmLine32; y2 = sy - AmLine8;
			DrawLine(sx, y1, x1, y2, AM_COLOR_DIM);
			DrawLine(sx, y1, x2, y2, AM_COLOR_DIM);
			DrawLine(sx, sy, x1, y2, AM_COLOR_DIM);
			DrawLine(sx, sy, x2, y2, AM_COLOR_DIM);
		}
		if ((flags & (MAPFLAG_HORZDOOR | MAPFLAG_HORZGRATE | MAPFLAG_HORZARCH)) == 0)
			DrawLine(sx, sy - AmLine16, sx + AmLine32, sy, AM_COLOR_DIM);
	}
	if (do_cave_horz) {
		if (flags & MAPFLAG_VERTDOOR) {
			x1 = sx - AmLine32; x2 = sx - AmLine16; y1 = sy + AmLine16; y2 = sy + AmLine8;
			DrawLine(sx, y1, sx - AmLine8, y1 - AmLine4, AM_COLOR_DIM);
			DrawLine(x1, sy, x1 + AmLine8, sy + AmLine4, AM_COLOR_DIM);
			DrawLine(x2, y1, x1, y2, AM_COLOR_BRIGHT);
			DrawLine(x2, y1, sx, y2, AM_COLOR_BRIGHT);
			DrawLine(x2, sy, x1, y2, AM_COLOR_BRIGHT);
			DrawLine(x2, sy, sx, y2, AM_COLOR_BRIGHT);
		} else
			DrawLine(sx, sy + AmLine16, sx - AmLine32, sy, AM_COLOR_DIM);
	}
	if (do_cave_vert) {
		if (flags & MAPFLAG_HORZDOOR) {
			x1 = sx + AmLine16; x2 = sx + AmLine32; y1 = sy + AmLine16; y2 = sy + AmLine8;
			DrawLine(sx, y1, sx + AmLine8, y1 - AmLine4, AM_COLOR_DIM);
			DrawLine(x2, sy, x2 - AmLine8, sy + AmLine4, AM_COLOR_DIM);
			DrawLine(x1, y1, sx, y2, AM_COLOR_BRIGHT);
			DrawLine(x1, y1, x2, y2, AM_COLOR_BRIGHT);
			DrawLine(x1, sy, sx, y2, AM_COLOR_BRIGHT);
			DrawLine(x1, sy, x2, y2, AM_COLOR_BRIGHT);
		} else
			DrawLine(sx, sy + AmLine16, sx + AmLine32, sy, AM_COLOR_DIM);
	}
}

/* DrawAutomapPlr's arrow, at the player's place on the map */
static void AmPlayer(const AutomapDraw &d, int x, int y)
{
	const IblisAutomap *m = d.pMap;
	const int AmLine16 = d.nLine16, AmLine8 = d.nLine8, AmLine4 = d.nLine4;
	const auto L = [&](int a, int b, int c, int e) { m->DrawLine(a, b, c, e, AM_COLOR_PLAYER); };
	y -= AmLine8;
	switch (m->nDir) {
	case DIR_N: L(x, y, x, y - AmLine16); L(x, y - AmLine16, x - AmLine4, y - AmLine8); L(x, y - AmLine16, x + AmLine4, y - AmLine8); break;
	case DIR_NE: L(x, y, x + AmLine16, y - AmLine8); L(x + AmLine16, y - AmLine8, x + AmLine8, y - AmLine8); L(x + AmLine16, y - AmLine8, x + AmLine8 + AmLine4, y); break;
	case DIR_E: L(x, y, x + AmLine16, y); L(x + AmLine16, y, x + AmLine8, y - AmLine4); L(x + AmLine16, y, x + AmLine8, y + AmLine4); break;
	case DIR_SE: L(x, y, x + AmLine16, y + AmLine8); L(x + AmLine16, y + AmLine8, x + AmLine8 + AmLine4, y); L(x + AmLine16, y + AmLine8, x + AmLine8, y + AmLine8); break;
	case DIR_S: L(x, y, x, y + AmLine16); L(x, y + AmLine16, x + AmLine4, y + AmLine8); L(x, y + AmLine16, x - AmLine4, y + AmLine8); break;
	case DIR_SW: L(x, y, x - AmLine16, y + AmLine8); L(x - AmLine16, y + AmLine8, x - AmLine4 - AmLine8, y); L(x - AmLine16, y + AmLine8, x - AmLine8, y + AmLine8); break;
	case DIR_W: L(x, y, x - AmLine16, y); L(x - AmLine16, y, x - AmLine8, y - AmLine4); L(x - AmLine16, y, x - AmLine8, y + AmLine4); break;
	case DIR_NW: L(x, y, x - AmLine16, y - AmLine8); L(x - AmLine16, y - AmLine8, x - AmLine8, y - AmLine8); L(x - AmLine16, y - AmLine8, x - AmLine4 - AmLine8, y); break;
	}
}

#include "town_automap.h"
/* Old Tristram's map (owner, 2026-12-15: "the auto map in Tristram needs to be d1 auto map"). Diablo's single player
 * shows none in town; this is DevilutionX's (town.cpp DrlgTPass3's automap.dun, InitAutomap's town tile types),
 * drawn with Diablo's shapes as the dungeons' and learned as the player sees, as there. The warps still closed, the
 * Hive and the Crypt change it as DevilutionX's DrlgTPass3, TownCloseHive, TownOpenHive and TownOpenGrave do; each is
 * known open by a square of its open look (tools/convert_levels.py's square_sets, as the town is installed). */
static void AutomapTown(const IblisAutomap *pMap)
{
	if (pMap->nWidth < 112 || pMap->nHeight < 112)
		return;
	AmSaveCharacter();
	const unsigned long long nKey = (unsigned long long)(unsigned)pMap->nLevelId << 32;   /* the same town every game */
	auto it = AutomapLevels().find(nKey);
	if (it == AutomapLevels().end()) {
		AutomapLevel tAm = {};
		for (size_t i = 1; i <= sizeof(kTownAutomapAmp) / sizeof(kTownAutomapAmp[0]) && i < 512; i++)
			tAm.aType[i] = kTownAutomapAmp[i - 1];
		tAm.aType[5] = AMT_CAVE_BOTTOM_CORNER;   /* InitAutomap's DTYPE_TOWN: tileTypes[4], [12], [13] */
		tAm.aType[13] = AMT_CAVE_RIGHT_CORNER;
		tAm.aType[14] = AMT_CAVE_LEFT_CORNER;
		AmSaveApply(nKey, tAm);
		it = AutomapLevels().emplace(nKey, tAm).first;
	}
	WORD aGrid[DMAXX * DMAXY];
	for (int x = 0; x < DMAXX; x++)
		for (int y = 0; y < DMAXY; y++)
			aGrid[x * DMAXY + y] = kTownAutomapDun[y * 40 + x];
	const auto G = [&](int x, int y) -> WORD & { return aGrid[x * DMAXY + y]; };
	const auto Pillar = [&](int x, int y) { return pMap->pPillars[x + pMap->nWidth * y]; };
	if (Pillar(48, 20) != 1174) { G(20, 7) = 10; G(20, 6) = 8; }           /* the Catacombs' warp closed */
	if (Pillar(16, 68) != 1209) G(4, 30) = 8;                               /* the Caves' */
	if (Pillar(36, 78) != 1236) { G(15, 35) = 7; G(16, 35) = 7; G(17, 35) = 7; }   /* Hell's */
	if (Pillar(79, 60) == 1162)                                             /* the Hive open, or closed */
		G(36, 27) = 47;
	else {
		G(35, 27) = 18;
		G(36, 27) = 63;
	}
	if (Pillar(36, 21) == 1330) { G(14, 8) = 47; G(14, 7) = 47; }          /* the Crypt open */
	AutomapDraw d = { pMap, &it->second, 32, 16, 8, 4, 2, aGrid, 8 };
	const int nPX = pMap->nX256 >> 8, nPY = pMap->nY256 >> 8;
	if (!pMap->bDraw) {
		AmVision(d, nPX, nPY, 10);
		AmSaveTick(nKey);
		return;
	}
	/* DevilutionX's DrawAutomap in town: the map's first tile at the town's square 8, 8 (a dungeon's at 16, 16) */
	const int cx = (pMap->nLeft + pMap->nRight) / 2, cy = (pMap->nTop + pMap->nBottom) / 2;
	const int nTX256 = (pMap->nX256 - 8 * 256 - 256) / 2, nTY256 = (pMap->nY256 - 8 * 256 - 256) / 2;
	for (int mx = 0; mx < DMAXX; mx++) {
		for (int my = 0; my < DMAXY; my++) {
			const WORD maptype = AmType(d, mx, my, TRUE);
			if (!maptype)
				continue;
			const int dx256 = mx * 256 - nTX256, dy256 = my * 256 - nTY256;
			const int sx = cx + (dx256 - dy256) * d.nLine32 / 256, sy = cy + (dx256 + dy256) * d.nLine16 / 256;
			if (sx < pMap->nLeft - 64 || sx > pMap->nRight + 64 || sy < pMap->nTop - 64 || sy > pMap->nBottom + 64)
				continue;
			AmTile(d, sx, sy, maptype);
		}
	}
	AmPlayer(d, cx, cy);
}

static void Automap(const IblisAutomap *pMap)
{
	if (pMap->nSize < (int)sizeof(IblisAutomap) || !pMap->pPillars || !pMap->pSol || !pMap->szParam)
		return;
	if (*pMap->szParam && (!pMap->pMegatiles || pMap->nMegaWidth <= 0))
		return;
	const char *szParam = pMap->szParam;
	if (!*szParam) {   /* Old Tristram, the one map place with an automap (tools/d1_levels.py) */
		AutomapTown(pMap);
		return;
	}
	if (strncmp(szParam, "diablo:", 7) == 0)
		szParam += 7;
	const int nLevel = ParamLevel(szParam);
	if ((nLevel < 1 || nLevel > 24) && !IsSetLevel(nLevel))
		return;
	AmSaveCharacter();
	const unsigned long long nKey = ((unsigned long long)(unsigned)pMap->nLevelId << 32) | pMap->nGameSeed;
	auto it = AutomapLevels().find(nKey);
	if (it == AutomapLevels().end()) {   /* InitAutomap: the tileset's AMP, by megatile */
		AutomapLevel tAm = {};
		char szName[64];
		DWORD dwTiles = 0;
		if (nLevel == SET_LEVEL + SL_WOODS)   /* Diablo has no map of the town's tiles: rocks, water and walls are dots */
			for (int x = 0; x < DMAXX; x++)
				for (int y = 0; y < DMAXY; y++) {
					int nShut = 0;
					for (int k = 0; k < 4; k++)
						nShut += pMap->pSol[16 + 2 * x + (k & 1) + pMap->nWidth * (16 + 2 * y + (k >> 1))] & 1;
					if (nShut >= 3)
						tAm.aType[pMap->pMegatiles[x * DMAXY + y]] = MAPFLAG_DIRT << 8;
				}
		else try {
			BYTE *pAFile = LoadFileInMem(TilesetFile(nLevel, "AMP", szName, sizeof(szName)), &dwTiles);
			dwTiles /= 2;
			for (DWORD i = 1; i <= dwTiles && i < 512; i++)
				tAm.aType[i] = pAFile[2 * (i - 1)] + (pAFile[2 * (i - 1) + 1] << 8);
			mem_free_dbg(pAFile);
		} catch (const Fatal &tFatal) {
			gpEngine->Log(tFatal.szText);
		}
		AmSaveApply(nKey, tAm);
		it = AutomapLevels().emplace(nKey, tAm).first;
	}
	{   /* a Secluded shrine used in this level: all of it seen (UseShrine) */
		std::lock_guard<std::mutex> tGuard(Reveal().tLock);
		if (Reveal().aLevels.erase(pMap->nLevelId))
			memset(it->second.aView, 1, sizeof(it->second.aView)), AmSave().bDirty = true;
	}
	AutomapDraw d = { pMap, &it->second, 32, 16, 8, 4, 2, NULL, 16 };   /* AutoMapScale 50 */
	/* the player's square (Diablo's dungeon squares, as the engine's) */
	const int nPX = pMap->nX256 >> 8, nPY = pMap->nY256 >> 8;
	if (pMap->nSize >= (int)(offsetof(IblisAutomap, nOriginY) + sizeof(int))) {   /* Hidden Paths: the squares within each circle that is his (Iblis-Engine 0629) */
		std::vector<RevealCircle> aCircles;
		{
			std::lock_guard<std::mutex> tGuard(Reveal().tLock);
			aCircles.swap(RevealCircles());
		}
		for (const RevealCircle &c : aCircles) {
			if (c.nOwnerId != pMap->nPlayerId)
				continue;
			const int nCX = (c.nX - pMap->nOriginX) >> 1, nCY = (c.nY - pMap->nOriginY) >> 1;
			for (int x = nCX - c.nSquares; x <= nCX + c.nSquares; x++)
				for (int y = nCY - c.nSquares; y <= nCY + c.nSquares; y++)
					if ((x - nCX) * (x - nCX) + (y - nCY) * (y - nCY) <= c.nSquares * c.nSquares)
						AmSetView(d, x, y);
		}
	}
	if (!pMap->bDraw) {   /* his sight: ProcessVisionList's DoVision for him, radius _pLightRad 10 */
		AmVision(d, nPX, nPY, 10);
		/* and BFLAG_LIT, each player's vision at his light radius (ProcessVisionList), for drawing monsters only where
		 * lit (scrollrt.cpp DrawMonsterHelper; Iblis-Engine 0397). Diablo's town is lit throughout; the engine draws
		 * every monster there */
		if (pMap->nSize >= (int)(offsetof(IblisAutomap, pViewers) + sizeof(pMap->pViewers)) && pMap->pSeen) {
			memset(pMap->pSeen, 0, (size_t)pMap->nWidth * pMap->nHeight);
			LitVision(pMap, nPX, nPY, pMap->nRadius);
			for (int v = 0; v < pMap->nViewers; v++)
				LitVision(pMap, pMap->pViewers[2 * v], pMap->pViewers[2 * v + 1], pMap->nRadius);
		}
		AmSaveTick(nKey);
		return;
	}
	/* DrawAutomap: each megatile at its place, the player's position at the area's centre; a megatile is two squares
	 * across, its diamond AmLine64 x AmLine32 */
	const int cx = (pMap->nLeft + pMap->nRight) / 2, cy = (pMap->nTop + pMap->nBottom) / 2;
	const int nTX256 = (pMap->nX256 - 16 * 256 - 256) / 2, nTY256 = (pMap->nY256 - 16 * 256 - 256) / 2;   /* megatiles, centre 0 */
	for (int mx = 0; mx < AmMost(d); mx++) {
		for (int my = 0; my < AmMost(d); my++) {
			const WORD maptype = AmType(d, mx, my, TRUE);
			if (!maptype)
				continue;
			const int dx256 = mx * 256 - nTX256, dy256 = my * 256 - nTY256;
			const int sx = cx + (dx256 - dy256) * d.nLine32 / 256, sy = cy + (dx256 + dy256) * d.nLine16 / 256;
			if (sx < pMap->nLeft - 64 || sx > pMap->nRight + 64 || sy < pMap->nTop - 64 || sy > pMap->nBottom + 64)
				continue;
			AmTile(d, sx, sy, maptype);
		}
	}
	AmPlayer(d, cx, cy);
}

/* for the stores (darkening_stores.cpp): Diablo's item index as the Darkening's base code, and a level's Diablo dungeon
 * level (0 for one this library didn't make) */
/* the quest piece of a level of the game (setpc_x, setpc_y), for darkening_quests.cpp's drops that count from it; a
 * "diablo:" level's from darkening_diablo.dll. 0 when the level isn't the Darkening's. */
extern "C" __declspec(dllexport) int DarkeningSetPiece(int nLevelId, unsigned int nGameSeed, int nDifficulty, int *pnX, int *pnY)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return 0;
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		typedef int (*SetPieceFn)(int, unsigned int, int, int *, int *);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		SetPieceFn pfn = hDiablo ? (SetPieceFn)GetProcAddress(hDiablo, "DarkeningSetPiece") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, pnX, pnY) : 0;
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	UsedLevel *pLevel = ObjectsOf(nLevelId, nLevel, nGameSeed, nDifficulty);
	if (!pLevel)
		return 0;
	*pnX = pLevel->nSetX;
	*pnY = pLevel->nSetY;
	return 1;
}

/* a quest's map changes on a level of the game (quests.cpp ResyncQuests' ObjChangeMapResync, M_DoTalk's and MAI_SnotSpil's
 * ObjChangeMap), worked out on the level as made for the game's seed: the squares whose pieces change (x, y, pillar, SOL,
 * counted from the level's corner, as QuestLevelSquare takes them). nQuest and nStage say which:
 * - Q_LTBANNER (7), on dungeon level 4, by its var1: 1 the corner of Banner2 (setpc_x + setpc_w - 2, setpc_y + setpc_h - 2
 *   to setpc_x + setpc_w + 1, setpc_y + setpc_h + 1: InitQuests sets var1 1, so from the start); 2 that and Snotspill's
 *   half (setpc_x, setpc_y to setpc_x + setpc_w / 2 + 2, setpc_y + setpc_h / 2 - 2); 3 the whole piece (to
 *   setpc_x + setpc_w + 1, setpc_y + setpc_h + 1).
 * - Q_NAKRUL (21), on dungeon level 24 (Hellfire's): his door opens (OperateNakrulLever: pieces 298, 301, 300 and 299
 *   at UberRow, UberCol and the squares beside it).
 * Not done: the doors and objects ObjChangeMap's AddL1Objs adds in the opened part, and DRLG_MRectTrans's see-through
 * region (TransVal 9). A "diablo:" level's from darkening_diablo.dll. Returns the count, -1 when not the Darkening's. */
/* The objects ObjChangeMap's AddL1Objs adds as Ogden's Sign opens level 4 (monster.cpp M_DoTalk's TEXT_BANNER10: stage
 * 2, Snotspill's half; MAI_SnotSpil's TEXT_BANNER12: stage 3, the whole piece): on the squares the stage opens, a light
 * (piece 270), a door opening left (44, 51, 214) or right (46, 56), as {x, y, 0 light / 1 left door / 2 right door}.
 * Only squares the stage changed to such a piece: Diablo's AddL1Objs adds one on every such piece of the region, so a
 * door it already had gets a second, unseen one; not here. Returns how many, -1 for no such level. */
extern "C" __declspec(dllexport) int DarkeningQuestMapObjects(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nQuest, int nStage,
    int (*aObjects)[3], int nMax)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return -1;
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		typedef int (*MapObjectsFn)(int, unsigned int, int, int, int, int (*)[3], int);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		MapObjectsFn pfn = hDiablo ? (MapObjectsFn)GetProcAddress(hDiablo, "DarkeningQuestMapObjects") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nQuest, nStage, aObjects, nMax) : -1;
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	if (nQuest != Q_LTBANNER || nLevel != 4 || (nStage != 2 && nStage != 3))
		return 0;
	gtAi.nLevelId = -1;
	try {
		gbMaxPlayers = 1;
		SetRndSeed((int)nGameSeed);
		for (int i = 0; i < NUMLEVELS; i++)
			glSeedTbl[i] = GetRndSeed();
		InitQuests();
		DarkeningCreateLevel(nLevel);
	} catch (const Fatal &) {
		return 0;
	}
	if (!pMegaTiles || setpc_w <= 0)
		return 0;
	ObjChangeMapResync(setpc_x + setpc_w - 2, setpc_y + setpc_h - 2, setpc_x + setpc_w + 1, setpc_y + setpc_h + 1);   /* stage 1 */
	int x1 = setpc_x, y1 = setpc_y, x2 = (setpc_w >> 1) + setpc_x + 2, y2 = (setpc_h >> 1) + setpc_y - 2;
	if (nStage == 3) {
		ObjChangeMapResync(x1, y1, x2, y2);   /* stage 2 first */
		x2 = setpc_x + setpc_w + 1;
		y2 = setpc_y + setpc_h + 1;
	}
	static int aWas[DUN_MOST][DUN_MOST];
	memcpy(aWas, dPiece, sizeof(aWas));
	ObjChangeMapResync(x1, y1, x2, y2);
	int n = 0;
	for (int j = 2 * y1 + 16; j < 2 * y2 + 17 && j < MAXDUNY; j++)
		for (int i = 2 * x1 + 16; i < 2 * x2 + 17 && i < MAXDUNX; i++) {
			const int pn = dPiece[i][j];
			if (pn == aWas[i][j] || n >= nMax)
				continue;
			const int nKind = pn == 270 ? 0 : (pn == 44 || pn == 51 || pn == 214) ? 1 : (pn == 46 || pn == 56) ? 2 : -1;
			if (nKind < 0)
				continue;
			aObjects[n][0] = i;
			aObjects[n][1] = j;
			aObjects[n][2] = nKind;
			n++;
		}
	return n;
}

extern "C" __declspec(dllexport) int DarkeningQuestMapChange(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nQuest, int nStage,
    int (*aSquares)[4], int nMax)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return -1;
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		typedef int (*MapChangeFn)(int, unsigned int, int, int, int, int (*)[4], int);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		MapChangeFn pfn = hDiablo ? (MapChangeFn)GetProcAddress(hDiablo, "DarkeningQuestMapChange") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nQuest, nStage, aSquares, nMax) : -1;
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	if (!((nQuest == Q_LTBANNER && nLevel == 4 && nStage >= 1) || (nQuest == 21 /* Q_NAKRUL */ && nLevel == 24)
	        || (nQuest == Q_BLIND && nLevel == 7) || (nQuest == Q_WARLORD && nLevel == 13) || (nQuest == Q_SCHAMB && nLevel == 6)
	        || (nQuest == Q_BETRAYER && nLevel == SET_LEVEL + SL_VILEBETRAYER)))
		return 0;
	gtAi.nLevelId = -1;   /* Diablo's squares are this level's now: the AI's level is made again when next needed */
	try {
		gbMaxPlayers = 1;
		SetRndSeed((int)nGameSeed);
		for (int i = 0; i < NUMLEVELS; i++)
			glSeedTbl[i] = GetRndSeed();
		InitQuests();
		DarkeningCreateLevel(nLevel);
	} catch (const Fatal &) {
		return 0;
	}
	if (!pMegaTiles)
		return 0;
	static int aWas[DUN_MOST][DUN_MOST];
	memcpy(aWas, dPiece, sizeof(aWas));
	if (nQuest == Q_LTBANNER) {
		if (setpc_w <= 0)
			return 0;
		ObjChangeMapResync(setpc_x + setpc_w - 2, setpc_y + setpc_h - 2, setpc_x + setpc_w + 1, setpc_y + setpc_h + 1);
		if (nStage == 2)
			ObjChangeMapResync(setpc_x, setpc_y, (setpc_w >> 1) + setpc_x + 2, (setpc_h >> 1) + setpc_y - 2);
		if (nStage >= 3)
			ObjChangeMapResync(setpc_x, setpc_y, setpc_x + setpc_w + 1, setpc_y + setpc_h + 1);
	}
	/* a quest book read in an earlier game (Diablo keeps the level as the player left it): OperateBookLever's ObjChangeMap
	 * over the Book of the Blind's range (AddBookLever: setpc_x, setpc_y to setpc_x + setpc_w + 1, setpc_y + setpc_h + 1)
	 * and the Steel Tome's (to setpc_x + setpc_w, setpc_y + setpc_h), OperateSChambBk's ObjChangeMapResync over the
	 * Mythical Book's (AddSCambBook: as the Blind's); only the pieces, as ObjChangeMapResync puts them */
	if (nQuest == Q_BETRAYER)
		OpenLair(DarkeningLairStage(nGameSeed, nStage));
	if (nQuest == Q_BLIND || nQuest == Q_SCHAMB || nQuest == Q_WARLORD) {
		if (setpc_w <= 0)
			return 0;
		const int nExtra = nQuest == Q_WARLORD ? 0 : 1;
		ObjChangeMapResync(setpc_x, setpc_y, setpc_x + setpc_w + nExtra, setpc_y + setpc_h + nExtra);
	}
#ifdef HELLFIRE
	if (nQuest == Q_NAKRUL) {   /* OperateNakrulLever, SyncNakrulRoom: Na-Krul's door on level 24 opens */
		if (UberRow <= 0 || UberCol < 2)
			return 0;
		dPiece[UberRow][UberCol] = 298;
		dPiece[UberRow][UberCol - 1] = 301;
		dPiece[UberRow][UberCol - 2] = 300;
		dPiece[UberRow][UberCol + 1] = 299;
	}
#endif
	char szName[64];
	DWORD nSol = 0;
	BYTE *pSol = LoadFileInMem(TilesetFile(nLevel, "SOL", szName, sizeof(szName)), &nSol);
	int n = 0;
	for (int x = 0; x < MAXDUNX; x++)
		for (int y = 0; y < MAXDUNY; y++) {
			if (dPiece[x][y] == aWas[x][y] || n >= nMax)
				continue;
			const int nPiece = dPiece[x][y];
			aSquares[n][0] = x;
			aSquares[n][1] = y;
			aSquares[n][2] = nPiece > 0 ? nPiece - 1 : 0xFFFF;
			aSquares[n][3] = pSol && nPiece > 0 && (DWORD)nPiece <= nSol ? pSol[nPiece - 1] : 0;
			n++;
		}
	if (pSol)
		mem_free_dbg(pSol);
	return n;
}

/* the Cornerstone of the World on dungeon level 21 (Hellfire's drlg_l1.cpp: the square of piece 317, CornerStone.x and
 * .y), for darkening_quests.cpp; 1 with *pnX, *pnY, 0 when not that level or not found */
extern "C" __declspec(dllexport) int DarkeningCornerstone(int nLevelId, unsigned int nGameSeed, int *pnX, int *pnY)
{
#ifdef HELLFIRE
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end() || ParamLevel(itParam->second.c_str()) != 21)
		return 0;
	gtAi.nLevelId = -1;
	try {
		gbMaxPlayers = 1;
		SetRndSeed((int)nGameSeed);
		for (int i = 0; i < NUMLEVELS; i++)
			glSeedTbl[i] = GetRndSeed();
		InitQuests();
		DarkeningCreateLevel(21);
	} catch (const Fatal &) {
		return 0;
	}
	if (CornerStone.x <= 0 || CornerStone.y <= 0)
		return 0;
	*pnX = CornerStone.x;
	*pnY = CornerStone.y;
	return 1;
#else
	(void)nLevelId;
	(void)nGameSeed;
	(void)pnX;
	(void)pnY;
	return 0;
#endif
}

/* the monsters Diablo placed on a level of the game (the Poisoned Water's "every monster dead"), -1 when the level
 * isn't the Darkening's */
extern "C" __declspec(dllexport) int DarkeningLevelMonsters(int nLevelId, unsigned int nGameSeed, int nDifficulty)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return -1;
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		typedef int (*MonstersFn)(int, unsigned int, int);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		MonstersFn pfn = hDiablo ? (MonstersFn)GetProcAddress(hDiablo, "DarkeningLevelMonsters") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty) : -1;
#else
		szParam += 7;
#endif
	}
	UsedLevel *pLevel = ObjectsOf(nLevelId, ParamLevel(szParam), nGameSeed, nDifficulty);
	return pLevel ? pLevel->nMonsters : -1;
}

/* M_DoTalk for a monster of a level of the game that talks (its "(talking)" row clicked; darkening_quests.cpp's
 * MonsterTalk): the text it says now (its mtalkmsg; 0 when it has none to say), and the next as its AI then moves it on
 * (MAI_Garbud, MAI_Zhar, MAI_Lachdanan: the next text once the player's view is elsewhere, which Diablo's dFlags here
 * never show, so at once); *pnNext 0 when the talk is over and it fights (MGOAL_NORMAL: Gharbad after TEXT_GARBUD4,
 * Zhar after TEXT_ZHAR2, the Warlord after TEXT_WARLRD9, once their speech has played in Diablo; here as the text
 * starts). Its Diablo slot stays planned
 * for the unit its row is then swapped for. */
extern "C" __declspec(dllexport) int DarkeningMonsterTalk(int nLevelId, unsigned int nGameSeed, int nDifficulty, unsigned int nUnitId,
    const char *szClass, int nX, int nY, int *pnNext)
{
	*pnNext = 0;
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return -1;
#ifdef HELLFIRE
	if (itParam->second.compare(0, 7, "diablo:") == 0) {
		typedef int (*TalkFn)(int, unsigned int, int, unsigned int, const char *, int, int, int *);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		TalkFn pfn = hDiablo ? (TalkFn)GetProcAddress(hDiablo, "DarkeningMonsterTalk") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nUnitId, szClass, nX, nY, pnNext) : -1;
	}
#endif
	if (!LoadAiLevel(nLevelId, nGameSeed, nDifficulty) || nX < 0 || nY < 0 || nX >= MAXDUNX || nY >= MAXDUNY)
		return -1;
	int nUnique;
	const int nType = MonsterType(szClass, &nUnique);
	if (nType < 0)
		return -1;
	int i = -1;
	const auto it = gtAi.aSlots.find(nUnitId);
	if (it != gtAi.aSlots.end())
		i = it->second;
	else
		i = PlannedNear(nType, nUnique, nX, nY, 4);
	if (i < 0)
		return -1;
	MonsterStruct &m = monster[i];
	const int nText = m.mtalkmsg;
	if (!nText || (m._mgoal != MGOAL_INQUIRING && m._mgoal != MGOAL_TALKING))
		return 0;
	m._mgoal = MGOAL_TALKING;
	/* MAI_SnotSpil: TEXT_BANNER10 becomes TEXT_BANNER11 once the player looks away (here at once), which he says at each
	 * talk until given the banner (TEXT_BANNER12, set by darkening_quests.cpp), after which he fights */
	if ((nText >= TEXT_GARBUD1 && nText < TEXT_GARBUD4) || nText == TEXT_ZHAR1 || nText == TEXT_VEIL9 || nText == TEXT_BANNER10) {
		m.mtalkmsg++;
		m._mgoal = MGOAL_INQUIRING;
	} else if (nText == TEXT_BANNER11) {
		m._mgoal = MGOAL_INQUIRING;
	} else if (nText == TEXT_GARBUD4 || nText == TEXT_ZHAR2 || nText == TEXT_WARLRD9 || nText == TEXT_VEIL11 || nText == TEXT_BANNER12) {
		m._mgoal = MGOAL_NORMAL;
		m._msquelch = UCHAR_MAX;
		m.mtalkmsg = 0;
		if (it != gtAi.aSlots.end())
			gtAi.aSlots.erase(it);
		gtAi.aPlanned[i] = 1;   /* for the fighting row's unit, where it stands */
	}
	*pnNext = m.mtalkmsg;
	return nText;
}

/* TalktoMonster for a monster of a level of the game that talks: its next text set (Lachdanan given the Golden Elixir:
 * TEXT_VEIL11), as DarkeningMonsterTalk finds it; 1 when set */
extern "C" __declspec(dllexport) int DarkeningMonsterSetTalk(int nLevelId, unsigned int nGameSeed, int nDifficulty, unsigned int nUnitId,
    const char *szClass, int nX, int nY, int nText)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return 0;
#ifdef HELLFIRE
	if (itParam->second.compare(0, 7, "diablo:") == 0) {
		typedef int (*SetFn)(int, unsigned int, int, unsigned int, const char *, int, int, int);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		SetFn pfn = hDiablo ? (SetFn)GetProcAddress(hDiablo, "DarkeningMonsterSetTalk") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nUnitId, szClass, nX, nY, nText) : 0;
	}
#endif
	if (!LoadAiLevel(nLevelId, nGameSeed, nDifficulty) || nX < 0 || nY < 0 || nX >= MAXDUNX || nY >= MAXDUNY)
		return 0;
	int nUnique;
	const int nType = MonsterType(szClass, &nUnique);
	if (nType < 0)
		return 0;
	const auto it = gtAi.aSlots.find(nUnitId);
	const int i = it != gtAi.aSlots.end() ? it->second : PlannedNear(nType, nUnique, nX, nY, 4);
	if (i < 0)
		return 0;
	monster[i].mtalkmsg = nText;
	monster[i]._mgoal = MGOAL_INQUIRING;
	return 1;
}

/* SpawnQuestItem's random place (randarea): a square whose randarea x randarea block from it is free (ItemPlace), drawn
 * as Diablo draws it, from the game's seed and the level's; 1 with *pnX, *pnY */
extern "C" __declspec(dllexport) int DarkeningQuestItemSpot(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nArea, int *pnX, int *pnY)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return 0;
#ifdef HELLFIRE
	if (itParam->second.compare(0, 7, "diablo:") == 0) {
		typedef int (*SpotFn)(int, unsigned int, int, int, int *, int *);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		SpotFn pfn = hDiablo ? (SpotFn)GetProcAddress(hDiablo, "DarkeningQuestItemSpot") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nArea, pnX, pnY) : 0;
	}
#endif
	if (!LoadAiLevel(nLevelId, nGameSeed, nDifficulty))
		return 0;
	SetRndSeed(nGameSeed ^ (unsigned int)(nLevelId * 7919));
	for (int nTries = 1; nTries < 20000; nTries++) {
		if (nTries > 1000 && nArea > 1)
			nArea--;
		const int x = random_(0, MAXDUNX), y = random_(0, MAXDUNY);
		bool bFree = true;
		for (int i = 0; i < nArea && bFree; i++)
			for (int j = 0; j < nArea && bFree; j++)
				bFree = x + i < MAXDUNX && y + j < MAXDUNY && FloorItemPlace(x + i, y + j);
		if (bFree) {
			*pnX = x;
			*pnY = y;
			return 1;
		}
	}
	return 0;
}

/* SpawnQuestItem's random place as ResyncQuests draws it, single player: the level as LoadGameLevel leaves it before
 * ResyncQuests, a first visit's (InitMonsters, InitObjects, InitItems and the theme rooms as MakeLevel makes them, then
 * glMid3Seed and glEndSeed drawn; InitMissiles and InitDead draw nothing) or a later one's (the level's seed again and
 * InitMonsters alone, LoadLevel restoring the rest), then random squares until a randarea x randarea block is free
 * (ItemSpaceOk; after 1000 tries the block shrinks). The Golden Elixir on level 15 and the Fungal Tome on level 9.
 * Not counted: the player's own square (dPlayer), set before ResyncQuests in Diablo. 1 with *pnX, *pnY. */
extern "C" __declspec(dllexport) int DarkeningQuestItemSpotDiablo(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nArea, int bVisited,
    int *pnX, int *pnY)
{
	const auto itParam = gaLevelParams.find(nLevelId);
	if (itParam == gaLevelParams.end())
		return 0;
	const char *szParam = itParam->second.c_str();
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		typedef int (*SpotFn)(int, unsigned int, int, int, int, int *, int *);
		HMODULE hDiablo = GetModuleHandleA("darkening_diablo.dll");
		SpotFn pfn = hDiablo ? (SpotFn)GetProcAddress(hDiablo, "DarkeningQuestItemSpotDiablo") : NULL;
		return pfn ? pfn(nLevelId, nGameSeed, nDifficulty, nArea, bVisited, pnX, pnY) : 0;
#else
		szParam += 7;
#endif
	}
	const int nLevel = ParamLevel(szParam);
	if (nLevel < 1 || nLevel > 24)
		return 0;
	try {
		int nAfterMonsters, nBeforeThemes;
		MakeLevel(nLevel, nGameSeed, nDifficulty, &nAfterMonsters, &nBeforeThemes);
		if (!bVisited) {
			GetRndSeed();   // glMid3Seed
			GetRndSeed();   // glEndSeed
		} else {
			InitLevelMonsters();
			memset(dMonster, 0, sizeof(dMonster));
			SetRndSeed(glSeedTbl[currlevel]);
			GetLevelMTypes();
			InitThemes();
			SetRndSeed(glSeedTbl[currlevel]);
			InitMonsters();
		}
	} catch (const Fatal &) {
		return 0;
	}
	gtAi.nLevelId = -1;   // Diablo's globals are this one's now
	int nTries = 0;
	for (;;) {
		nTries++;
		if (nTries > 1000 && nArea > 1)
			nArea--;
		if (nTries > 200000)
			return 0;
		const int x = random_(0, MAXDUNX), y = random_(0, MAXDUNY);
		bool bFailed = false;
		for (int i = 0; i < nArea && !bFailed; i++)
			for (int j = 0; j < nArea && !bFailed; j++)
				bFailed = i + x >= MAXDUNX || j + y >= MAXDUNY || !ItemSpaceOk(i + x, j + y);
		if (!bFailed) {
			*pnX = x;
			*pnY = y;
			return 1;
		}
	}
}

/* a Diablo drop for a monster row (Drop, monster.drop "darkening.drop"), for a quest's drop from a monster that
 * talks (M_DoTalk's SpawnItem: Gharbad's gift) */
extern "C" __declspec(dllexport) int DarkeningMonsterDropFor(IblisMonsterDrop *pDrop)
{
	return Drop(pDrop);
}

extern "C" const char *DarkeningItemCode(int nIndex)
{
	return ItemCode(nIndex);
}
extern "C" int DarkeningDungeonLevelOf(int nLevelId)
{
	const auto it = gaLevelParams.find(nLevelId);
	if (it == gaLevelParams.end())
		return 0;
	const int nLevel = ParamLevel(it->second.c_str());
	if (nLevel == SET_LEVEL + SL_HOUSE)   /* in town: no quest of the dungeon level its demon is of has anything here */
		return 0;
	if (IsSetLevel(nLevel))
		return DungeonLevel(nLevel);
	return nLevel >= 1 && nLevel <= 24 ? nLevel : 0;
}

/* a place of a quest's own, not one of the dungeon's levels, whatever dungeon level it is played as */
extern "C" int DarkeningIsSetPlace(int nLevelId)
{
	const auto it = gaLevelParams.find(nLevelId);
	return it != gaLevelParams.end() && IsSetLevel(ParamLevel(it->second.c_str()));
}

void RegisterSpells(const IblisEngine *pEngine);
void RegisterUniques(const IblisEngine *pEngine);
void RegisterWarrior(const IblisEngine *pEngine);
void RegisterMonk(const IblisEngine *pEngine);
void RegisterQuests(const IblisEngine *pEngine);   // darkening_quests.cpp

extern "C" IBLIS_MOD_EXPORT int IblisModInit(const IblisEngine *pEngine)
{
	gpEngine = pEngine;
	if (pEngine->nSize < (int)sizeof(IblisEngine))   // ReadFile came after the first engine of interface 1
		return 0;
	pEngine->Register("level.generate", "darkening.dungeon", (void *)&Dungeon);
	pEngine->Register("level.populate", "darkening.monsters", (void *)&PlaceMonsters);
	pEngine->Register("monster.drop", "darkening.drop", (void *)&Drop);
	pEngine->Register("automap.draw", "darkening.automap", (void *)&Automap);
	pEngine->Register("object.operate", "darkening:cairn", (void *)&UseSeaStone);
	pEngine->Register("object.operate", "darkening:key_barrel", (void *)&UseKeyBarrel);
	pEngine->Register("object.operate", "darkening:forge_lever", (void *)&UseForgeLever);
	pEngine->Register("object.operate", "darkening:clearwater", (void *)&UseClearwater);
	pEngine->Register("object.operate", "darkening:wanderers_chest", (void *)&UseWanderersChest);
	pEngine->Register("object.operate", "darkening:traveller", (void *)&UseTraveller);
	pEngine->Register("object.operate", "darkening:hellforge", (void *)&UseStays);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, ObjectSpawnMonster) + sizeof(void *)))
		for (int ot = 0; ot < (int)(sizeof(kObjectRow) / sizeof(kObjectRow[0])); ot++)   /* Diablo's barrels, chests and sarcophagi; the others fall back */
			if (const char *szRow = kObjectRow[ot])
			if (szRow && (strstr(szRow, "door") || strstr(szRow, ":shrine") || strstr(szRow, ":barrel") || strstr(szRow, "chest") || strstr(szRow, ":sarc") || !strcmp(szRow + 17, "skelbook")
			    || !strcmp(szRow + 17, "bookstand") || !strcmp(szRow + 17, "bookcasel") || !strcmp(szRow + 17, "bookcaser")
			    || !strcmp(szRow + 17, "decap") || !strcmp(szRow + 17, "armorstand") || !strcmp(szRow + 17, "weaponrack")
			    || !strcmp(szRow + 17, "lazstand") || !strcmp(szRow + 17, "lever") || !strcmp(szRow + 17, "switchskl")
			    || !strcmp(szRow + 17, "blindbook") || !strcmp(szRow + 17, "bloodbook") || !strcmp(szRow + 17, "pedistal")
			    || !strcmp(szRow + 17, "book2r") || !strcmp(szRow + 17, "book2l") || !strcmp(szRow + 17, "steeltome")
			    || !strcmp(szRow + 17, "goatshrine") || !strcmp(szRow + 17, "cauldron"))
			    && !strstr(szRow, "signchest"))
			{
				pEngine->Register("object.operate", szRow + 7, (void *)&UseObject);
				if (HasCryptArt(ot))
					pEngine->Register("object.operate", (std::string(szRow + 7) + "_crypt").c_str(), (void *)&UseObject);
				if (HasHiveArt(ot))
					pEngine->Register("object.operate", (std::string(szRow + 7) + "_hive").c_str(), (void *)&UseObject);
				/* the Rogue's sight of traps (Iblis-Engine 0355); an engine without the kind refuses these */
				pEngine->Register("object.label", (std::string("label:") + (szRow + 7)).c_str(), (void *)&ObjectLabel);
				if (HasCryptArt(ot))
					pEngine->Register("object.label", (std::string("label:") + (szRow + 7) + "_crypt").c_str(), (void *)&ObjectLabel);
				if (HasHiveArt(ot))
					pEngine->Register("object.label", (std::string("label:") + (szRow + 7) + "_hive").c_str(), (void *)&ObjectLabel);
			}
	for (const char *szAi : kAiNames)
		pEngine->Register("monster.ai", szAi, (void *)&Chase);
	pEngine->Register("quest.event", "darkening.packs", (void *)&Died);
#ifdef HELLFIRE
	RegisterUniques(pEngine);   // darkening_uniques.cpp: only with strength.txt
	RegisterWarrior(pEngine);   // darkening_warrior.cpp: the same
	RegisterMonk(pEngine);   // darkening_monk.cpp: the same
	RegisterSpells(pEngine);   // darkening_spells.cpp: the spells in native code (darkening.dll only)
	RegisterQuests(pEngine);   // darkening_quests.cpp: the quests and Old Tristram's people, darkening.dll only (the
	                           // Diablo build's registrations are read by LoadDiablo: its level.populate is the dungeons')
#endif
	return IBLIS_MOD_INTERFACE;
}
