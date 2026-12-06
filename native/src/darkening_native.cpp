/* The Darkening's native code for Iblis Engine (Iblis-Engine engine/include/IblisModApi.h; docs/MODDING.md, "Native
 * mods" and "Generated levels and exits"): Diablo I's dungeon generators as the engine's level.generate behaviour
 * "darkening.dungeon".
 *
 * The generators are Devilution's own (native/devilution/Source, Sustainable Use License, see native/CHANGES.md), built
 * unchanged. This file is what Diablo I's game does around them for one level, in Devilution's order:
 *   multi.cpp NetInit:      SetRndSeed(game seed); glSeedTbl[i] = GetRndSeed() for every level
 *   quests.cpp InitQuests:  single player's quests, chosen from glSeedTbl[15]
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
#include <new>
#include <string>

/* ---- what the generators use from the rest of Devilution's game ---- */

BYTE gbMaxPlayers = 1;
DWORD glSeedTbl[NUMLEVELS];
BOOL svgamode;
BOOL light4flag;
BOOL leveldebug;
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

/* multi.cpp InitLevelType, as it is */
static int InitLevelType(int l)
{
	if (l == 0)
		return DTYPE_TOWN;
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

/* Diablo I's file names, read from the Darkening's converted files: a tileset's TIL and SOL as converted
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
	if (sExt != ".dun" && sExt != ".til" && sExt != ".sol") {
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
		szSet = nLevel < 21 ? "Levels\\L1Data\\L1" : "NLevels\\L5Data\\L5";
		break;
	case DTYPE_CATACOMBS:
		szSet = "Levels\\L2Data\\L2";
		break;
	case DTYPE_CAVES:
		szSet = nLevel < 17 ? "Levels\\L3Data\\L3" : "NLevels\\L6Data\\L6";
		break;
	default:
		szSet = "Levels\\L4Data\\L4";
		break;
	}
	snprintf(szBuffer, nBuffer, "%s.%s", szSet, szExtension);
	return szBuffer;
}

/* diablo.cpp LoadLvlGFX (the megatiles) and CreateLevel for currlevel, with glSeedTbl and the quests set */
extern "C" void DarkeningCreateLevel(int nLevel)
{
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
		break;
	case DTYPE_CAVES:
		CreateL3Dungeon(glSeedTbl[currlevel], ENTRY_MAIN);
		InitL3Triggers();
		break;
	default:
		CreateL4Dungeon(glSeedTbl[currlevel], ENTRY_MAIN);
		InitL4Triggers();
		break;
	}
}

#ifdef HELLFIRE
/* "diablo:N": the level as Diablo 1.09 makes it, from the same code built without HELLFIRE (darkening_diablo.dll,
 * beside this library) */
static IblisLevelGenerateFn gpfnDiablo;
static IblisLevelPopulateFn gpfnDiabloPopulate;
static int RegisterDiablo(const char *szKind, const char *szName, void *pfn)
{
	if (strcmp(szKind, "level.generate") == 0)
		gpfnDiablo = (IblisLevelGenerateFn)pfn;
	else if (strcmp(szKind, "level.populate") == 0)
		gpfnDiabloPopulate = (IblisLevelPopulateFn)pfn;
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

static int Dungeon(IblisLevelRequest *pRequest)
{
	const char *szParam = pRequest->szParam;
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		return DiabloDungeon(pRequest);
#else
		szParam += 7;
#endif
	}
	const int nLevel = atoi(szParam);
#ifdef HELLFIRE
	const int nLast = 24;
#else
	const int nLast = 16;
#endif
	if (nLevel < 1 || nLevel > nLast) {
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
		for (int y = 0; y < MAXDUNY; y++) {
			for (int x = 0; x < MAXDUNX; x++) {
				const int nPiece = dPiece[x][y];
				pRequest->pPillars[x + MAXDUNX * y] = nPiece > 0 ? (unsigned short)(nPiece - 1) : 0xFFFF;
				pRequest->pSol[x + MAXDUNX * y] = nPiece > 0 && (DWORD)nPiece <= nSol ? pSol[nPiece - 1] : 0;
				nHash = (nHash ^ (unsigned)nPiece) * 16777619u;
			}
		}
		mem_free_dbg(pSol);
		pSol = NULL;
		/* the stairs, the first of each kind */
		pRequest->nExits = 0;
		static const int kExitMessages[3] = { WM_DIABPREVLVL, WM_DIABNEXTLVL, WM_DIABTWARPUP };
		for (int nExit = 0; nExit < 3; nExit++) {
			for (int t = 0; t < numtrigs; t++) {
				if (trigs[t]._tmsg == kExitMessages[nExit]) {
					IblisLevelExit &tExit = pRequest->aExits[pRequest->nExits++];
					tExit.nExit = nExit;
					tExit.nX = trigs[t]._tx;
					tExit.nY = trigs[t]._ty;
					break;
				}
			}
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
	for (int i = 0; i < nRows; i++)
		if (Base(aNames[i]) == szName)
			return aIds[i].c_str();
	return NULL;
}

static int PlaceMonsters(IblisPopulateRequest *pRequest)
{
	const char *szParam = pRequest->szParam;
	if (strncmp(szParam, "diablo:", 7) == 0) {
#ifdef HELLFIRE
		return DiabloPopulate(pRequest);
#else
		szParam += 7;
#endif
	}
	const int nLevel = atoi(szParam);
	if (nLevel < 1 || nLevel > 24)
		return 0;
	try {
		gbMaxPlayers = 1;
		gnDifficulty = pRequest->nDifficulty;
		SetRndSeed((int)pRequest->nGameSeed);
		for (int i = 0; i < NUMLEVELS; i++)
			glSeedTbl[i] = GetRndSeed();
		InitQuests();
		currlevel = nLevel;
		leveltype = InitLevelType(nLevel);
		InitLevelMonsters();
		DarkeningCreateLevel(nLevel);
		FillSolidBlockTbls();
		SetRndSeed(glSeedTbl[currlevel]);
		GetLevelMTypes();
		InitThemes();
		SetRndSeed(glSeedTbl[currlevel]);
		GetRndSeed();   // glMid1Seed
		InitMonsters();
		int nMissing = 0;
		pRequest->nSpawns = 0;
		for (int a = 0; a < nummonsters && pRequest->nSpawns < IBLIS_POPULATE_MAX; a++) {
			const int m = monstactive[a];
			const MonsterStruct &tMonster = monster[m];
			if (m < MAX_PLRS || (tMonster._mx == 1 && tMonster._my == 0))   // the players' golems' places, off the map
				continue;
			const char *szRow = NULL;
			if (tMonster._uniqtype)
				szRow = MonsterRow(-1, UniqMonst[tMonster._uniqtype - 1].mName);
			if (!szRow)
				szRow = MonsterRow(tMonster.MType->mtype, tMonster.MData->mName);
			if (!szRow) {
				nMissing++;
				continue;
			}
			IblisSpawn &tSpawn = pRequest->pSpawns[pRequest->nSpawns++];
			tSpawn.szMonster = szRow;
			tSpawn.nX = tMonster._mx;
			tSpawn.nY = tMonster._my;
		}
		char szLine[160];
		snprintf(szLine, sizeof(szLine), "monsters of dungeon level %d (game seed %u, difficulty %d): %d placed, %d types, %d with no row",
		    nLevel, pRequest->nGameSeed, pRequest->nDifficulty, pRequest->nSpawns, nummtypes, nMissing);
		gpEngine->Log(szLine);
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
 * For now one behaviour stands for all of them: in reach it attacks, with a target in sight it walks to it, else it
 * stands. Diablo's own routines (monster.cpp MAI_*) come next. */
static void Chase(const IblisMonster *pMonster)
{
	if (pMonster->nTargetId && pMonster->bInMeleeRange)
		gpEngine->AiAttack(IBLIS_MODE_ATTACK1);
	else if (pMonster->nTargetId)
		gpEngine->AiApproach(0);
	else
		gpEngine->AiIdle(20);
}
static const char *const kAiNames[] = {
	"d1zombie", "d1fat", "d1skelsd", "d1skelbow", "d1scav", "d1rhino", "d1goatmc", "d1goatbow", "d1fallen", "d1magma",
	"d1skelking", "d1bat", "d1garg", "d1cleaver", "d1succ", "d1sneak", "d1storm", "d1fireman", "d1garbud", "d1acid",
	"d1aciduniq", "d1golum", "d1zhar", "d1snotspil", "d1snake", "d1counslr", "d1mega", "d1diablo", "d1lazurus",
	"d1lazhelp", "d1lachdan", "d1warlord", "d1firebat", "d1torchant", "d1horkdmn", "d1lich", "d1archlich", "d1psychorb",
	"d1necromorb", "d1bonedemon",
};

extern "C" IBLIS_MOD_EXPORT int IblisModInit(const IblisEngine *pEngine)
{
	gpEngine = pEngine;
	if (pEngine->nSize < (int)sizeof(IblisEngine))   // ReadFile came after the first engine of interface 1
		return 0;
	pEngine->Register("level.generate", "darkening.dungeon", (void *)&Dungeon);
	pEngine->Register("level.populate", "darkening.monsters", (void *)&PlaceMonsters);
	for (const char *szAi : kAiNames)
		pEngine->Register("monster.ai", szAi, (void *)&Chase);
	return IBLIS_MOD_INTERFACE;
}
