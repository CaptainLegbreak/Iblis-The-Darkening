/* The Darkening's quests in native code, on Iblis Engine's quest pieces (its docs/QUESTS.md, framework step D8).
 *
 * So far:
 * - The Butcher (Q_BUTCHER): the Wounded Townsman by the Cathedral's stairs (placed by darkening.town, PlaceTown) tells of
 *   him when first talked to (TEXT_BUTCH9, Wound01), which puts the quest in the log; talked to again, the player says
 *   his own line (PS_WARR8 and the others' 8); the Butcher's death ends the quest with the player's line 80 (CheckQuestKill:
 *   done, whatever it was before; Diablo plays the line 30 ticks later, here at once). His "fresh meat" (USFX_CLEAVER) is
 *   his monsounds row's Init (tools/monster_pack.py). The Cleaver is his own drop (darkening.drop). Once the quest has
 *   begun (TownDead: not QUEST_INIT, and in the log if active) the townsman lies still as the "Slain Townsman"
 *   (darkening:town_deadguy_slain, swapped in for the game when the player joins it or the quest changes: Iblis-Engine
 *   0140; in a game with several players, the first one's quest decides).
 *   Once the quest is done he is left out when town next loads (InitTowners; TownPeople, Iblis-Engine 0343).
 * - Diablo's town warps (not a quest in Diablo, but the same kind of per-character progress): Diablo's stairs up
 * to town on dungeon levels 5, 9 and 13 (WM_DIABTWARPUP) set a bit of the player's pTownWarps (1, 2, 4), and in town
 * InitTownTriggers then opens the matching warp down (49,21 to the Catacombs, 17,69 to the Caves, 41,80 to Hell).
 * Here each is a linked pair of exits (the town's exit 1 to 3, the level's exit 2), which the engine opens both ways:
 * - the bit is set when the player comes into level 5, 9 or 13 (Diablo: when he takes its stairs up; the pair makes
 *   them one way, so they open with the level);
 * - each time he comes into one of the Darkening's places, the pairs of his bits are opened in the game (ExitSet), as
 *   InitTownTriggers does on each visit to town.
 * - the town looks it, as T_Pass3 draws it: a warp's entrance open once its bit is set, else closed (TownLook).
 * Differences from Diablo: in a game with several players, one player's warps open for all (the engine's exits are the
 * game's); Diablo's multiplayer opens all three for everyone. With Hellfire on (HellfireOn), each also opens once the
 * character is level 10, 15 or 20, as Hellfire 1.01's single-player InitTownTriggers does (pTownWarps & 1 ||
 * _pLevel >= 10, & 2 || 15, & 4 || 20; owner's request 2026-12-18); the bits themselves are only ever set by the levels.
 * The bits are kept with the character, in the mod's state block of difficulty 0 (Diablo's pTownWarps is the
 * character's, whatever the game). */
#include <string>
#include "IblisModApi.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <time.h>
#include <iterator>
#include <algorithm>
#include <map>
#include <vector>
#include <set>
#ifdef _WIN32   /* on Linux native/linux/windows.h has it */
extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);
#endif

extern const IblisEngine *gpEngine;
int DarkeningLairStage(unsigned int nSeed, int nStage);   /* darkening_native.cpp */
int DarkeningStrangeMapOn();   /* darkening_native.cpp */
int DarkeningOpenPentagram(unsigned int nSeed, int aSquares[][4], int nMax);   // darkening_native.cpp
int DarkeningExitAt(int nLevelId, int nExit, int *pnX, int *pnY);   // the same
int DarkeningSeaStone(int nLevelId, int nX, int nY);   /* darkening_native.cpp, too */
extern const int kSeaStones[4][2];
extern const int kForgeStones[3][2], kForgeLever[2];
extern const int kBarrels[8][2];
bool DarkeningHavenDoor(int nX, int nY);
bool DarkeningHavenOpen(unsigned int nSeed, int nSet);

namespace {

/* the mod this library was loaded for: iblis-darkening, or the Diablo II classes' build under its own id beside it
 * (tools/engine_pack.py), whose settings and kept state are its own */
static const char *ModId()
{
	return gpEngine->szModId && *gpEngine->szModId ? gpEngine->szModId : "iblis-darkening";
}

/* The Hellfire switch (the manifest's setting "hellfire", Iblis-Engine 0435; the design: mod/manifest.json "hellfire",
 * owner 2026-12-03): off, a game leaves out Hellfire's quests (the quest log), its townsfolk (Lester, the Complete Nut,
 * Celia) and its places (the Hive's and the Crypt's ways in from town, and the Rune Bomb, the Cathedral Map and the
 * Cornerstone that open and use them). A character's Hellfire progress is kept, never cleared: with Hellfire on again
 * it is there. Off also without hellfire.mpq (the setting's "needs"). Read each time, on the server: its reading is
 * the game's, so in multiplayer the host's setting holds. An engine without settings: on. */
bool HellfireOn()
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, ModSetting) + sizeof(void *)) || !gpEngine->ModSetting)
		return true;
	return gpEngine->ModSetting((std::string(ModId()) + ":hellfire").c_str()) != 0;
}

/* the character's quest state, as kept (its version first, so later quests can grow it): one block per difficulty;
 * the town warps are read from and kept in difficulty 0's (Diablo's pTownWarps is the character's) */
enum { QUEST_INIT = 0, QUEST_ACTIVE = 1, QUEST_DONE = 2 };   /* Diablo's _qactive (its QUEST_NOTAVAIL never: every
                                                                quest is in every game, owner 2026-12-02) */
struct Quest {
	unsigned char nActive;   /* _qactive */
	unsigned char nVar1;     /* _qvar1 */
	unsigned char bLog;      /* _qlog: in the quest log */
	unsigned char nVar2;     /* _qvar2 (0 in states written before 2026-12-11, as Diablo starts it) */
};
enum { Q_ROCK = 0, Q_MUSHROOM = 1, Q_GARBUD = 2, Q_LTBANNER = 7, Q_ZHAR = 3, Q_VEIL = 4, Q_WARLORD = 11, Q_BLIND = 8, Q_BLOOD = 9, Q_ANVIL = 10, Q_SKELKING = 12, Q_PWATER = 13, Q_SCHAMB = 14, Q_DIABLO = 5, Q_BUTCHER = 6, Q_BETRAYER = 15, Q_GRAVE = 16, Q_FARMER = 17, Q_DEFILER = 20, Q_NAKRUL = 21, Q_CORNSTN = 22, Q_JERSEY = 23 };   /* Diablo's quest ids (Devilution enums.h quest_id) */
/* the cut quests, The Darkening 2's (rules/darkening/cut_quests.json, in its order) */
enum { CQ_STRANGEMAP = 0, CQ_BUTCHERCHAMBER, CQ_UBERS, CQ_WORMLAIR, CQ_SHADOWFANG, CQ_TREMAIN, CQ_SUNLESSSEA, CQ_IZUAL, CQ_ANDARIEL, CQ_HORAZON, CQ_ERRANDS, CQ_TRADER };
struct Errand {
	unsigned char nErrand;   /* errands.h ER_..., 0 none open */
	unsigned char nLast;     /* the one before it */
	unsigned char nCount;    /* how many of aPick */
	unsigned char nStep;
	unsigned short aPick[6];   /* what is wanted: rows of data/darkening/errands.txt */
};
struct QuestState {
	unsigned int nVersion;   /* 3 (2: no nVisited; 1: the town warps alone) */
	unsigned int nTownWarps; /* Diablo's pTownWarps: 1 Catacombs, 2 Caves, 4 Hell */
	Quest aQuests[24];       /* by Diablo's quest id */
	unsigned int nVisited;   /* Diablo's _pLvlVisited: bit n for dungeon level n (1 to 24) */
	unsigned int aUniques[4];   /* version 4: Diablo's UniqueItemFlag, bit n for UniqueItemList's n (the uniques made) */
	Quest aCut[16];          /* version 5, The Darkening 2's alone: the cut quests, by CQ_... (nVar1, nVar2: each quest's own) */
	Errand aErrands[6];      /* version 6: the townspeople's errands (errands.h) */
};
bool CutQuestsOn();   /* below */
void OpenPentagram(const IblisQuestEvent *pEvent, const QuestState &tState);
extern "C" int DarkeningDungeonLevelOf(int nLevelId);   /* darkening_native.cpp */
extern "C" const char *DarkeningItemCode(int nIndex);   /* darkening_native.cpp: Diablo's item index as the base code */
enum { IDI_INFRARING = 8, IDI_ROCK = 9, IDI_OPTAMULET = 10, IDI_TRING = 11, IDI_GLDNELIX = 15, IDI_ANVIL = 16, IDI_BLDSTONE = 21, IDI_ARMOFVAL = 28,
    IDI_BANNER = 12, IDI_MUSHROOM = 17, IDI_BRAIN = 18, IDI_FUNGALTM = 19, IDI_SPECELIX = 20, IDI_MAPOFDOOM = 22, IDI_RUNEBOMB = 39, IDI_AURIC = 41,
    IDI_NOTE1 = 42, IDI_NOTE2 = 43, IDI_NOTE3 = 44, IDI_FULLNOTE = 45 };
/* Hellfire's _qactive 10: Lester has given the Auric Amulet (towners.cpp TOWN_FARMER), past QUEST_DONE */
enum { QUEST_FARMER_REWARDED = 10 };
extern "C" int DarkeningMonsterTalk(int nLevelId, unsigned int nGameSeed, int nDifficulty, unsigned int nUnitId, const char *szClass, int nX,
    int nY, int *pnNext);   /* darkening_native.cpp */
extern "C" int DarkeningMonsterDropFor(IblisMonsterDrop *pDrop);   /* darkening_native.cpp */
extern "C" int DarkeningBaseDrops(const char *szCode);   /* darkening_native.cpp, and the next two: the errands' */
extern "C" int DarkeningBountySet(unsigned int nGameSeed, int nDifficulty, int u);   /* and these: their monsters */
extern "C" int DarkeningBountyPlanned(int nDungeonLevel, unsigned int nGameSeed, int nDifficulty, int *anUniques, int nMax);
extern "C" const char *DarkeningBountyRow(int u, const char **pszName, int *pnLevel);
extern "C" int DarkeningErrandSpot(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nArea, int nSalt, int *pnX, int *pnY);
extern "C" int DarkeningMonsterTypeOf(const char *szMonster);
extern "C" int DarkeningHousePick(int nDeepest, unsigned int nRoll);   /* the sick villager's house, and the next three */
extern "C" void DarkeningHouseSet(unsigned int nGameSeed, int nDifficulty, int u);
extern "C" const char *DarkeningHouseRow(int u);
extern "C" int DarkeningIsSetPlace(int nLevelId);
extern "C" int DarkeningTypeAt(int nType, int nDungeonLevel);
extern "C" int DarkeningAreaLevel(int nDlvl, int nDifficulty, int nPlayerLevel);
extern "C" int DarkeningErrandItem(IblisMonsterDrop *pDrop, int nLevel, int nDlvl, int nDifficulty, int nQuality, unsigned int nSeed);
extern "C" int DarkeningMonsterSetTalk(int nLevelId, unsigned int nGameSeed, int nDifficulty, unsigned int nUnitId, const char *szClass,
    int nX, int nY, int nText);   /* darkening_native.cpp */
extern "C" int DarkeningQuestItemSpot(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nArea, int *pnX, int *pnY);   /* darkening_native.cpp */
extern "C" int DarkeningQuestItemSpotDiablo(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nArea, int bVisited, int *pnX,
    int *pnY);   /* darkening_native.cpp */
static bool gbLevelSeenBefore;   /* the ENTER event being handled: the level had been visited before (_pLvlVisited) */
extern "C" int DarkeningTypeItemFor(IblisMonsterDrop *pDrop, int nDlvl, unsigned int nSeed, int bOnlyGood, int nItemType, int nMisc);   /* darkening_native.cpp */
extern "C" int DarkeningLevelMonsters(int nLevelId, unsigned int nGameSeed, int nDifficulty);   /* darkening_native.cpp */
extern "C" int DarkeningQuestMapChange(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nQuest, int nStage, int (*aSquares)[4],
    int nMax);   /* darkening_native.cpp */
extern "C" int DarkeningObjectVars(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nX, int nY, const char *szObject, int *pnVar2,
    int *pnVar8);   /* darkening_native.cpp */
extern "C" int DarkeningCornerstone(int nLevelId, unsigned int nGameSeed, int *pnX, int *pnY);   /* darkening_native.cpp */
extern "C" int DarkeningNakrulLoot(IblisMonsterDrop *aDrops, int nMax, unsigned int nSeed, int nDifficulty);   /* darkening_native.cpp */
extern "C" void DarkeningDropFor(unsigned int nPlayerId);   /* darkening_native.cpp: whose drops follow the unique rule */
extern "C" int DarkeningSetPiece(int nLevelId, unsigned int nGameSeed, int nDifficulty, int *pnX, int *pnY);   /* darkening_native.cpp */   /* Diablo's _item_indexes (enums.h) */
extern "C" void StoresSetupTown(const IblisQuestEvent *pEvent, int nDeepest);   /* darkening_stores.cpp */
extern "C" bool StoresBoyHasItem(const IblisQuestEvent *pEvent);   // darkening_stores.cpp
extern "C" bool StoresTradeOn();
extern "C" bool StoresTrade(const IblisQuestEvent *pEvent, int nTowner, unsigned int nNpcId);
extern "C" void StoresSold(const IblisQuestEvent *pEvent);   // darkening_stores.cpp
extern "C" bool StoresMenu(const IblisQuestEvent *pEvent, int nTownMenu, int nMenu, int nRow, void (*pfnBack)(int nSelected));

/* the warps: the dungeon level's levels.txt Name (its exit 2 leads up to town) and the town's exit */
struct TownWarp {
	const char *szLevel;
	int nTownExit;
};
const TownWarp kWarps[3] = {
	{ "Darkening - Catacombs 1", 1 },
	{ "Darkening - Caves 1", 2 },
	{ "Darkening - Hell 1", 3 },
};

void WriteState(unsigned int nPlayerId, int nDifficulty, const QuestState &tState);
bool ReadState(unsigned int nPlayerId, int nDifficulty, QuestState &tState)
{
	memset(&tState, 0, sizeof(tState));
	const int nSize = gpEngine->StateRead(ModId(), nPlayerId, nDifficulty, &tState, sizeof(tState));
	if (nSize < 0)
		return false;   // no such player
	if (nSize < (int)(2 * sizeof(unsigned int)) || tState.nVersion < 1 || tState.nVersion > 6)
		memset(&tState, 0, sizeof(tState));
	else if (tState.nVersion == 1)   /* the town warps alone: no quests yet */
		memset(tState.aQuests, 0, sizeof(tState.aQuests));
	if (tState.nVersion < 3)   /* no levels kept as visited yet */
		tState.nVisited = 0;
	if (tState.nVersion < 4)   /* no uniques kept as made yet */
		memset(tState.aUniques, 0, sizeof(tState.aUniques));
	if (tState.nVersion < 5)   /* no cut quests yet */
		memset(tState.aCut, 0, sizeof(tState.aCut));
	if (tState.nVersion < 6)   /* no errands yet */
		memset(tState.aErrands, 0, sizeof(tState.aErrands));
	tState.nVersion = CutQuestsOn() ? 6 : 4;
	return true;
}

/* Diablo's single-player rule that a unique item is made once (items.cpp CheckUnique leaves out a unique whose
 * UniqueItemFlag is set; GetUniqueItem sets it; loadsave.cpp keeps the flags with the saved game, so they last for the
 * character, as the levels do here): whether unique nUnique (UniqueItemList's index) was made for the player in this
 * difficulty, and with bMark, that it is now. For darkening_native.cpp's drops (owner, 2026-12-15: "add the unique
 * rule"). */
extern "C" int DarkeningUniqueTaken(unsigned int nPlayerId, int nDifficulty, int nUnique, int bMark)
{
	QuestState tState;
	if (!nPlayerId || nUnique < 0 || nUnique >= 128 || !ReadState(nPlayerId, nDifficulty, tState))
		return 0;
	const unsigned int nBit = 1u << (nUnique & 31);
	const int bWas = (tState.aUniques[nUnique >> 5] & nBit) != 0;
	if (bMark && !bWas) {
		tState.aUniques[nUnique >> 5] |= nBit;
		WriteState(nPlayerId, nDifficulty, tState);
	}
	return bWas;
}

void WriteState(unsigned int nPlayerId, int nDifficulty, const QuestState &tState)
{
	/* 1.0's stays as it was, version 4 */
	gpEngine->StateWrite(ModId(), nPlayerId, nDifficulty, &tState, tState.nVersion < 5 ? (int)offsetof(QuestState, aCut) : (int)sizeof(tState));
}

/* the Diablo square the player clicked to drop an item (Iblis-Engine 0339's nTargetX, nTargetY: Diablo's InvPutItem checks
 * cursmx, cursmy), or where it landed with an older engine */
static void DropSquare(const IblisQuestEvent *pEvent, int *pnX, int *pnY)
{
	const bool bTarget = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nTargetY) + sizeof(int));
	*pnX = ((bTarget ? pEvent->nTargetX : pEvent->nX) - pEvent->nOriginX) >> 1;
	*pnY = ((bTarget ? pEvent->nTargetY : pEvent->nY) - pEvent->nOriginY) >> 1;
}


/* the player's own line for a quest moment, by his class (Devilution: PS_WARR8, PS_ROGUE8, PS_MAGE8, PS_MONK8 for 8;
 * the same with 80 and so on): the sounds.txt row "darkening:<class file><n>" */
void SoundLater(const char *szSound, int nTicks);   /* sfxdelay */
const char *ClassSound(const char *szClass, int nLine)
{
	static char szSound[48];
	const char *szFile = "warior";   /* a Diablo II class speaks as the Warrior */
	/* the Diablo classes by their playerclass.txt codes (dwr, drg, dsr, dmk: a quest event's szPlayerClass), as well as
	 * by name; until 2026-12-14 only the names were looked for, so the Rogue, Sorcerer and Monk spoke the Warrior's lines */
	if (szClass && (strcmp(szClass, "drg") == 0 || strstr(szClass, "rog") || strstr(szClass, "Rog")))
		szFile = "rogue";
	else if (szClass && (strcmp(szClass, "dsr") == 0 || strstr(szClass, "sor") || strstr(szClass, "Sor")))
		szFile = "mage";
	else if (szClass && (strcmp(szClass, "dmk") == 0 || strstr(szClass, "mon") || strstr(szClass, "Mon")))
		szFile = "monk";
	if (strcmp(szFile, "warior") == 0 && nLine >= 96 && nLine <= 98)   /* Sfx\Warrior\Wario96b.wav, Wario97, Wario98 */
		snprintf(szSound, sizeof(szSound), nLine == 96 ? "darkening:wario96b" : "darkening:wario%02d", nLine);
	else
		snprintf(szSound, sizeof(szSound), "darkening:%s%02d", szFile, nLine);
	return szSound;
}

/* The Butcher (Devilution towners.cpp TalkToTowner's TOWN_DEADGUY, quests.cpp CheckQuestKill's MT_CLEAVER) */
/* InitQTextMsg: a text of Diablo's text table at its scroll speed (txtspd) with its speech. Diablo's quest box where
 * the engine has it (QuestScroll, Iblis-Engine 0131: in the Darkening's places), else the talk box (QuestText). */
void QuestMessage(const char *szKey, const char *szSound, int nSpeed)
{
	if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestScroll) + sizeof(void *)) && gpEngine->QuestScroll)
		gpEngine->QuestScroll(szKey, szSound, nSpeed);
	else
		gpEngine->QuestText(szKey, szSound);
}

static int ButcherChamber();   /* its level, 0 in a pack without it; below */
void CutLine(const char *szLine);
void ButcherTalk(const IblisQuestEvent *pEvent, Quest &q)
{
	if (q.nActive == QUEST_ACTIVE && q.nVar1 == 1) {
		gpEngine->QuestSound(ClassSound(pEvent->szPlayerClass, 8));   /* PS_WARR8: the player's own line */
	} else if (q.nActive == QUEST_DONE && q.nVar1 == 1) {
		/* nothing said */
	} else if (q.nActive == QUEST_INIT || (q.nActive == QUEST_ACTIVE && q.nVar1 == 0)) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 1;
		if (pEvent->nDifficulty == 2 && ButcherChamber() > 0)
			CutLine("darkening:deadguy2");   /* on Hell, his earlier recording (owner, 2026-12-02), The Darkening 2's with the Butcher's Chamber */
		else
			QuestMessage("darkening:text:63", "darkening:wound01", 5);   /* TEXT_BUTCH9 (textdat.inc: speed 5, TSFX_WOUND) */
	}
}

void ButcherKill(const IblisQuestEvent *pEvent, Quest &q)
{
	q.nActive = QUEST_DONE;
	if (pEvent->nPlayerId)
		SoundLater(ClassSound(pEvent->szPlayerClass, 80), 30);   /* PS_WARR80 */
}

/* "The Butcher" and its unique "The Butcher (2)"; case-blind: the game keeps a monstats Id in lower case, and the
 * kill event gives it so ("the butcher") */
bool IsMonster(const char *szId, const char *szName)
{
	const size_t n = strlen(szName);
	for (size_t i = 0; i < n; i++)
		if (tolower((unsigned char)szId[i]) != tolower((unsigned char)szName[i]))
			return false;
	return szId[n] == 0 || szId[n] == ' ';
}

void TownWarps(const IblisQuestEvent *pEvent);
void FarmerTalk(const IblisQuestEvent *pEvent);   /* the Farmer's Orchard, below */
bool FarmerDrop(const IblisQuestEvent *pEvent);
bool HiveOpen(const QuestState &tQuests);
bool GraveDrop(const IblisQuestEvent *pEvent);   /* Grave Matters, below */
void DefilerEnter(const IblisQuestEvent *pEvent, int nDungeon);
void DungeonMessage(const IblisQuestEvent *pEvent, int nDungeon, unsigned int nVisited);
void DefilerKill(const IblisQuestEvent *pEvent);
bool BarmaidQuestTalk(const IblisQuestEvent *pEvent);

/* one of Old Tristram's people (a "darkening:town_" monstats Id, as the talk event names it, case aside) */
bool IsTowner(const char *szId)
{
	static const char kPrefix[] = "darkening:town_";
	for (int i = 0; kPrefix[i]; i++)
		if (!szId || tolower((unsigned char)szId[i]) != kPrefix[i])
			return false;
	return true;
}
void TownLook(const QuestState &tState, bool bHive, bool bCrypt);
void TownPeople(const QuestState &tState);
int MushroomMsg(const Quest &q);   /* the Black Mushroom, below */
bool WitchQuestTalk(const IblisQuestEvent *pEvent);
bool HealerMushroomTalk(const IblisQuestEvent *pEvent);
void TomeOwed(const IblisQuestEvent *pEvent);
void MushPatch(const IblisQuestEvent *pEvent);
void StoryBook(const IblisQuestEvent *pEvent);   /* Na-Krul, below */
void NakrulLever(const IblisQuestEvent *pEvent);
void NakrulKill(const IblisQuestEvent *pEvent);
void NakrulRoom(const IblisQuestEvent *pEvent);
bool TornNotes(const IblisQuestEvent *pEvent);
bool CornerstoneDrop(const IblisQuestEvent *pEvent);
void CornerstoneEnter(const IblisQuestEvent *pEvent);
void CornerstonePickup(const IblisQuestEvent *pEvent);
extern const char kCornerstoneKey[];
bool CornerstoneKeeps();
unsigned int &CornerstoneHeld(unsigned int nSeed);
extern "C" __declspec(dllexport) int DarkeningQuestVar1(unsigned int nPlayerId, int nDifficulty, int nQuest);   /* below */

/* Diablo's quest log (Iblis-Engine 0139): the player's lines, as StartQuestlog lists the quests: each shows while it is
 * QUEST_ACTIVE and in the log (_qlog), by its name (questlist's _qlstr: the "quests.global" strings, by quest number),
 * and a click on it replays its _qmsg. Sent when he joins a game and after a quest of his changes. */
struct LogLine {
	int nQuest;            /* Q_... */
	const char *szName;    /* the name's string key */
	const char *szText;    /* _qmsg's text, speech and speed (textdat.inc) */
	const char *szSound;
	int nSpeed;
};
const LogLine kLog[] = {
	{ Q_ROCK, "darkening:ui:quests.global.0", "darkening:text:115", "darkening:bsmith24", 5 },     /* TEXT_INFRA5 */
	{ Q_BLIND, "darkening:ui:quests.global.8", "darkening:text:237", "", 0 },   /* TEXT_BLINDING, by class (ClassBookText) */
	{ Q_BLOOD, "darkening:ui:quests.global.9", "darkening:text:236", "", 0 },   /* TEXT_BLOODY, by class (ClassBookText) */
	{ Q_GARBUD, "darkening:ui:quests.global.2", "darkening:text:144", "darkening:garbud01", 6 },   /* TEXT_GARBUD1 */
	{ Q_ZHAR, "darkening:ui:quests.global.3", "darkening:text:148", "darkening:zhar01", 6 },   /* TEXT_ZHAR1 */
	{ Q_VEIL, "darkening:ui:quests.global.4", "darkening:text:81", "darkening:lach01", 3 },   /* TEXT_VEIL9 */
	{ Q_WARLORD, "darkening:ui:quests.global.11", "darkening:text:238", "", 0 },   /* TEXT_BLOODWAR, by class (ClassBookText) */
	{ Q_SKELKING, "darkening:ui:quests.global.12", "darkening:text:1", "darkening:tavown21", 5 },   /* TEXT_KING2 */
	{ Q_PWATER, "darkening:ui:quests.global.13", "darkening:text:39", "darkening:healer20", 5 },   /* TEXT_POISON3 */
	{ Q_SCHAMB, "darkening:ui:quests.global.14", "darkening:text:235", "", 0 },   /* TEXT_BONER, by class (ClassBookText) */
	{ Q_ANVIL, "darkening:ui:quests.global.10", "darkening:text:88", "darkening:bsmith21", 5 },   /* TEXT_ANVIL5 */
	{ Q_BUTCHER, "darkening:ui:quests.global.6", "darkening:text:63", "darkening:wound01", 5 },   /* TEXT_BUTCH9 */
	{ Q_DIABLO, "darkening:ui:quests.global.5", "darkening:text:25", "darkening:storyt38", 5 },    /* TEXT_VILE3 */
	{ Q_BETRAYER, "darkening:ui:quests.global.15", "darkening:text:23", "darkening:storyt36", 3 }, /* TEXT_VILE1 */
	{ Q_FARMER, "darkening:ui:quests.global.17", "darkening:text:277", "darkening:farmer1", 3 },   /* TEXT_FARMER1 */
	{ Q_MUSHROOM, "darkening:ui:quests.global.1", "darkening:text:128", "darkening:witch22", 5 },   /* _qmsg: MushroomMsg */
	{ Q_LTBANNER, "darkening:ui:quests.global.7", "darkening:text:12", "darkening:tavown24", 5 },   /* TEXT_BANNER2 */
	{ Q_GRAVE, "darkening:ui:quests.global.16", "darkening:text:274", "darkening:bmaid27", 5 },   /* TEXT_GRAVE8 */
	{ Q_NAKRUL, "darkening:ui:quests.global.21", "darkening:text:291", "darkening:nakrul1", 5 },   /* _qmsg: the book read (var2 + 256) */
	{ Q_DEFILER, "darkening:ui:quests.global.20", "darkening:text:286", "darkening:defiler6", 5 },   /* 286 */
};

/* InitTowners, as the player comes into town or joins the game (Diablo makes town's people each time town loads): the
 * Wounded Townsman left out once the Butcher's quest is done, Lester once he has given the Auric Amulet (Hellfire's
 * Q_FARMER 10), through Iblis-Engine 0343's QuestMonsterRemove (for the game: in a game with several players the first
 * one's quests decide, as for TownDead) */
void TownPeople(const QuestState &tState)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestMonsterRemove) + sizeof(void *)) || !gpEngine->QuestMonsterRemove)
		return;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (nTown <= 0)
		return;
	if (tState.aQuests[Q_BUTCHER].nActive == QUEST_DONE) {
		gpEngine->QuestMonsterRemove(nTown, "darkening:town_deadguy");
		gpEngine->QuestMonsterRemove(nTown, "darkening:town_deadguy_slain");
	}
	if (tState.aQuests[Q_FARMER].nActive == QUEST_FARMER_REWARDED)
		gpEngine->QuestMonsterRemove(nTown, "darkening:town_farmer");
	if (!HellfireOn()) {   /* the Hellfire switch off: Hellfire's townsfolk left out (towners.txt's hellfire column) */
		gpEngine->QuestMonsterRemove(nTown, "darkening:town_farmer");
		gpEngine->QuestMonsterRemove(nTown, "darkening:town_cowfarm");
		gpEngine->QuestMonsterRemove(nTown, "darkening:town_girl");
	}
}

/* TownDead: the townsman is the Slain Townsman for the rest of the game once the Butcher's quest has begun */
void TownDead(const QuestState &tState)
{
	const Quest &q = tState.aQuests[Q_BUTCHER];
	if (q.nActive == QUEST_INIT || (q.nActive == QUEST_ACTIVE && !q.bLog))
		return;
	if (q.nActive == QUEST_DONE)   /* InitTowners leaves him out (TownPeople, as town loads) */
		return;
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestMonsterSwap) + sizeof(void *)) || !gpEngine->QuestMonsterSwap)
		return;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (nTown > 0)
		gpEngine->QuestMonsterSwap(nTown, "darkening:town_deadguy", "darkening:town_deadguy_slain");
}

/* the class's text of a quest book (InitObjects' sp_id, the quest's _qmsg): the Warrior's, the Rogue's (R), the
 * Sorcerer's (M) or the Monk's (H); a Diablo II class reads the Warrior's */
static const char *gszLogClass = "";   /* the class of the player whose log is sent (QuestEvent sets it) */
int ClassBookText(const char *szClass, int nWarrior, int nRogue, int nSorcerer, int nMonk)
{
	if (szClass && (strstr(szClass, "rog") || strstr(szClass, "Rog")))
		return nRogue;
	if (szClass && (strstr(szClass, "sor") || strstr(szClass, "Sor")))
		return nSorcerer;
	if (szClass && (strstr(szClass, "mon") || strstr(szClass, "Mon")))
		return nMonk;
	return nWarrior;
}
void TextSoundOf(int nText, const char **pszSound, int *pnSpeed);   /* text_sounds.txt's, below */
void CutLog(const QuestState &tState);   /* the cut quests', below */
void SendLog(const QuestState &tState)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestLogSet) + sizeof(void *)) || !gpEngine->QuestLogSet)
		return;
	const bool bHellfire = HellfireOn();
	for (const LogLine &l : kLog) {
		Quest q = tState.aQuests[l.nQuest];
		if (!bHellfire && l.nQuest >= Q_GRAVE)   /* the Hellfire switch off: Hellfire's quests out of the log, kept */
			q.bLog = 0;
		if (l.nQuest == Q_BLIND || l.nQuest == Q_BLOOD || l.nQuest == Q_SCHAMB || l.nQuest == Q_WARLORD) {   /* the class's _qmsg: TEXT_BLINDING, BLOODY, BONER, BLOODWAR */
			const int nText = l.nQuest == Q_BLIND ? ClassBookText(gszLogClass, 237, 245, 241, 261)
			    : l.nQuest == Q_BLOOD ? ClassBookText(gszLogClass, 236, 244, 240, 260)
			    : l.nQuest == Q_WARLORD ? ClassBookText(gszLogClass, 238, 246, 242, 262) : ClassBookText(gszLogClass, 235, 243, 239, 259);
			char szKey[32];
			snprintf(szKey, sizeof(szKey), "darkening:text:%d", nText);
			const char *szSound;
			int nSpeed;
			TextSoundOf(nText, &szSound, &nSpeed);
			gpEngine->QuestLogSet(l.szName, l.nQuest, q.nActive == QUEST_ACTIVE && q.bLog, szKey, szSound, nSpeed);
			continue;
		}
		if (l.nQuest == Q_MUSHROOM || (l.nQuest == Q_NAKRUL && q.nVar2)) {   /* its _qmsg as the quest has moved on */
			char szKey[32];
			const int nText = l.nQuest == Q_MUSHROOM ? MushroomMsg(q) : q.nVar2 + 256;
			snprintf(szKey, sizeof(szKey), "darkening:text:%d", nText);
			const char *szSound;
			int nSpeed;
			TextSoundOf(nText, &szSound, &nSpeed);
			gpEngine->QuestLogSet(l.szName, l.nQuest, q.nActive == QUEST_ACTIVE && q.bLog, szKey, szSound, nSpeed);
			continue;
		}
		gpEngine->QuestLogSet(l.szName, l.nQuest, q.nActive == QUEST_ACTIVE && q.bLog, l.szText, l.szSound, l.nSpeed);
	}
	CutLog(tState);
}

/* Diablo's stores (Devilution stores.cpp, towners.cpp TalkToTowner, TownerTalk), on Iblis-Engine 0153's store box: a
 * talk with a townsperson plays his greeting (InitQTextMsg of his first text: its speech, scrolled when the text table
 * says) and opens his menu (StartStore); "Talk to ..." opens S_StartTalk's (the active quests in the log that he has a
 * line for, "Gossip", "Back"), and Gossip shows one of his gossip texts, chosen as S_TalkEnter does from his _tSeed
 * (drawn when the player comes into town, as InitTownerInfo's GetRndSeed each time Diablo makes the town). So far
 * only talk: the buying, selling, repairing, recharging, identifying and Wirt's offer close the box (D9 next).
 * Hellfire's healer heals as his menu opens (HealerHeals). Differences from Diablo are kept in docs/HANDOFF.md. */
enum { MENU_SMITH = 1, MENU_HEALER, MENU_TAVERN, MENU_STORY, MENU_DRUNK, MENU_WITCH, MENU_BARMAID, MENU_BOY, MENU_GOSSIP = 100 };
struct MenuRow {
	int nRow;
	const char *szKey;   /* null: a line across the box (AddSLine) */
	int nFlags;
};
struct Store {
	const char *szTowner;   /* its monstats Id */
	const char *szType;     /* quest_talk.txt's townsperson */
	int nMenu;
	int nGreet, nGossipFrom, nGossipTo;   /* TEXT_GRISWOLD1 ... (towners.txt greetText, gossipFrom, gossipTo) */
	int nTalkRow;           /* its "Talk to ..." row */
	int nGoodbyeRow;        /* the row that closes it */
	const char *szTalkKey;  /* "Talk to Griswold": S_StartTalk's title */
	MenuRow aRows[10];
};
const int C = IBLIS_MENU_CENTRED, S = IBLIS_MENU_CHOOSABLE, GOLD = IBLIS_MENU_GOLD, BLUE = IBLIS_MENU_BLUE;
#define K(f, n) "darkening:ui:stores." f "." #n
const Store kStores[] = {
	{ "darkening:town_smith", "TOWN_SMITH", MENU_SMITH, 188, 189, 199, 10, 20, K("S_StartSmith", 3),
	  { { 1, K("S_StartSmith", 0), C | GOLD }, { 3, K("S_StartSmith", 1), C | GOLD }, { 7, K("S_StartSmith", 2), C | GOLD },
	    { 10, K("S_StartSmith", 3), C | BLUE | S }, { 12, K("S_StartSmith", 4), C | S }, { 14, K("S_StartSmith", 5), C | S },
	    { 16, K("S_StartSmith", 6), C | S }, { 18, K("S_StartSmith", 7), C | S }, { 20, K("S_StartSmith", 8), C | S }, { 5, 0, 0 } } },
	/* Hellfire's S_StartHealer: no "Receive healing" row */
	{ "darkening:town_healer", "TOWN_HEALER", MENU_HEALER, 169, 170, 178, 12, 16, K("S_StartHealer", 3),
	  { { 1, K("S_StartHealer", 0), C | GOLD }, { 3, K("S_StartHealer", 1), C | GOLD }, { 9, K("S_StartHealer", 2), C | GOLD },
	    { 12, K("S_StartHealer", 3), C | BLUE | S }, { 14, K("S_StartHealer", 4), C | S }, { 16, K("S_StartHealer", 5), C | S }, { 5, 0, 0 } } },
	{ "darkening:town_tavern", "TOWN_TAVERN", MENU_TAVERN, 160, 161, 168, 12, 18, K("S_StartTavern", 3),
	  { { 1, K("S_StartTavern", 0), C | GOLD }, { 3, K("S_StartTavern", 1), C | GOLD }, { 9, K("S_StartTavern", 2), C | GOLD },
	    { 12, K("S_StartTavern", 3), C | BLUE | S }, { 18, K("S_StartTavern", 4), C | S }, { 5, 0, 0 } } },
	{ "darkening:town_story", "TOWN_STORY", MENU_STORY, 150, 151, 159, 12, 18, K("S_StartStory", 2),
	  { { 2, K("S_StartStory", 0), C | GOLD }, { 9, K("S_StartStory", 1), C | GOLD }, { 12, K("S_StartStory", 2), C | BLUE | S },
	    { 14, K("S_StartStory", 3), C | S }, { 18, K("S_StartStory", 4), C | S }, { 5, 0, 0 } } },
	{ "darkening:town_drunk", "TOWN_DRUNK", MENU_DRUNK, 200, 201, 211, 12, 18, K("S_StartDrunk", 2),
	  { { 2, K("S_StartDrunk", 0), C | GOLD }, { 9, K("S_StartDrunk", 1), C | GOLD }, { 12, K("S_StartDrunk", 2), C | BLUE | S },
	    { 18, K("S_StartDrunk", 3), C | S }, { 5, 0, 0 } } },
	{ "darkening:town_witch", "TOWN_WITCH", MENU_WITCH, 212, 213, 223, 12, 20, K("S_StartWitch", 2),
	  { { 2, K("S_StartWitch", 0), C | GOLD }, { 9, K("S_StartWitch", 1), C | GOLD }, { 12, K("S_StartWitch", 2), C | BLUE | S },
	    { 14, K("S_StartWitch", 3), C | S }, { 16, K("S_StartWitch", 4), C | S }, { 18, K("S_StartWitch", 5), C | S },
	    { 20, K("S_StartWitch", 6), C | S }, { 5, 0, 0 } } },
	{ "darkening:town_bmaid", "TOWN_BMAID", MENU_BARMAID, 179, 180, 187, 12, 18, K("S_StartBarMaid", 2),
	  { { 2, K("S_StartBarMaid", 0), C | GOLD }, { 9, K("S_StartBarMaid", 1), C | GOLD }, { 12, K("S_StartBarMaid", 2), C | BLUE | S },
	    { 18, K("S_StartBarMaid", 3), C | S }, { 5, 0, 0 } } },
	/* S_StartBoy with an item for sale (boyitem), as Wirt has one */
	{ "darkening:town_pegboy", "TOWN_PEGBOY", MENU_BOY, 224, 225, 234, 8, 20, K("S_StartBoy", 1),
	  { { 2, K("S_StartBoy", 0), C | GOLD }, { 5, 0, 0 }, { 8, K("S_StartBoy", 1), C | BLUE | S }, { 12, K("S_StartBoy", 2), C | GOLD },
	    { 14, K("S_StartBoy", 3), C | GOLD }, { 16, K("S_StartBoy", 4), C | GOLD }, { 18, K("S_StartBoy", 5), C | S },
	    { 20, K("S_StartBoy", 6), C | S } } },
};
#undef K

/* Diablo's text table's speech, scrolling and speed (data/darkening/tables/text_sounds.txt: text, sound, scrolls, speed) */
struct TextInfo {
	char szSound[48];
	bool bScrolls;
	int nSpeed;
};
TextInfo gaTexts[400];
bool gbTexts;
void LoadTexts()
{
	if (gbTexts)
		return;
	gbTexts = true;
	unsigned int nSize = 0;
	const char *p = (const char *)gpEngine->ReadFile("data\\darkening\\tables\\text_sounds.txt", &nSize);
	if (!p)
		return;
	const char *pEnd = p + nSize;
	while (p < pEnd && *p != '\n')   /* the header */
		p++;
	while (p < pEnd) {
		p++;
		char szLine[160];
		int n = 0;
		while (p < pEnd && *p != '\n' && n < 159)
			szLine[n++] = *p++;
		szLine[n] = 0;
		int nText = -1, nSpeed = 0;
		char szSound[48] = "", szScrolls[16] = "";
		if (sscanf(szLine, "%d\t%47[^\t]\t%15[^\t]\t%d", &nText, szSound, szScrolls, &nSpeed) >= 3 && nText >= 0 && nText < 400) {
			snprintf(gaTexts[nText].szSound, sizeof(gaTexts[nText].szSound), "%s", szSound);
			gaTexts[nText].bScrolls = !strcmp(szScrolls, "true");
			gaTexts[nText].nSpeed = nSpeed;
		}
	}
}

void TextSoundOf(int nText, const char **pszSound, int *pnSpeed)
{
	LoadTexts();
	const bool bIn = nText >= 0 && nText < 400;
	*pszSound = bIn ? gaTexts[nText].szSound : "";
	*pnSpeed = bIn ? gaTexts[nText].nSpeed : 0;
}

/* InitQTextMsg(n): the text scrolled in Diablo's quest box when it scrolls, and its speech */
void CutMessage(int nLine);   /* below */
const int CUT_LINE = 1000;    /* a townsperson's line of a cut quest: kCutTalk's index past this */
void TextMessage(int nText)
{
	LoadTexts();
	if (nText >= CUT_LINE) {
		CutMessage(nText - CUT_LINE);
		return;
	}
	if (nText < 0 || nText >= 400)
		return;
	const TextInfo &t = gaTexts[nText];
	char szKey[32];
	snprintf(szKey, sizeof(szKey), "darkening:text:%d", nText);
	if (t.bScrolls)
		QuestMessage(szKey, t.szSound[0] ? t.szSound : 0, t.nSpeed);
	else if (t.szSound[0])
		gpEngine->QuestSound(t.szSound);
}

/* the quest lines a townsperson has (Qtalklist, data/darkening/tables/quest_talk.txt: quest, townsperson, textId, text) */
struct QuestTalk {
	const char *szQuest;
	int nQuest;            /* Diablo's quest id */
	const char *szName;    /* questlist's _qlstr, as the log has it */
};
const QuestTalk kQuestTalk[] = { { "darkening:q_rock", Q_ROCK, "darkening:ui:quests.global.0" },
	{ "darkening:q_blind", Q_BLIND, "darkening:ui:quests.global.8" },
	{ "darkening:q_blood", Q_BLOOD, "darkening:ui:quests.global.9" },
	{ "darkening:q_garbud", Q_GARBUD, "darkening:ui:quests.global.2" },
	{ "darkening:q_zhar", Q_ZHAR, "darkening:ui:quests.global.3" },
	{ "darkening:q_veil", Q_VEIL, "darkening:ui:quests.global.4" },
	{ "darkening:q_warlord", Q_WARLORD, "darkening:ui:quests.global.11" },
	{ "darkening:q_skelking", Q_SKELKING, "darkening:ui:quests.global.12" },
	{ "darkening:q_pwater", Q_PWATER, "darkening:ui:quests.global.13" },
	{ "darkening:q_schamb", Q_SCHAMB, "darkening:ui:quests.global.14" },
	{ "darkening:q_anvil", Q_ANVIL, "darkening:ui:quests.global.10" },
	{ "darkening:q_butcher", Q_BUTCHER, "darkening:ui:quests.global.6" },
	{ "darkening:q_betrayer", Q_BETRAYER, "darkening:ui:quests.global.15" },
	{ "darkening:q_grave", Q_GRAVE, "darkening:ui:quests.global.16" },
	{ "darkening:q_ltbanner", Q_LTBANNER, "darkening:ui:quests.global.7" },
	{ "darkening:q_mushroom", Q_MUSHROOM, "darkening:ui:quests.global.1" } };
int QuestTalkText(const char *szType, const char *szQuest)
{
	unsigned int nSize = 0;
	const char *p = (const char *)gpEngine->ReadFile("data\\darkening\\tables\\quest_talk.txt", &nSize);
	if (!p)
		return -1;
	char szWant[96];
	const int nWant = snprintf(szWant, sizeof(szWant), "%s\t%s\t", szQuest, szType);
	for (const char *q = p, *pEnd = p + nSize; q < pEnd; ) {
		const char *pLine = q;
		while (q < pEnd && *q != '\n')
			q++;
		if (q - pLine > nWant && !strncmp(pLine, szWant, nWant)) {
			const char *pId = pLine + nWant;
			while (pId < q && *pId != '\t')   /* TEXT_BUTCH5 */
				pId++;
			return pId < q ? atoi(pId + 1) : -1;
		}
		q++;
	}
	return -1;
}

/* the cut quests' lines (rules/darkening/cut_quests.json speech): recorded and never in Diablo's text table, each a string and a
 * sound of the same key. Who says what about a quest that is active, in "Talk to ..."'s list as Diablo's own quests' lines are */
struct CutTalk {
	int nQuest;            /* CQ_... */
	const char *szType;    /* as Store's */
	const char *szLine;
};
const CutTalk kCutTalk[] = {
	{ CQ_WORMLAIR, "TOWN_HEALER", "darkening:healer24" }, { CQ_WORMLAIR, "TOWN_BMAID", "darkening:bmaid05" }, { CQ_WORMLAIR, "TOWN_SMITH", "darkening:bsmith05" },
	{ CQ_WORMLAIR, "TOWN_DRUNK", "darkening:drunk05" }, { CQ_WORMLAIR, "TOWN_PEGBOY", "darkening:pegboy05" }, { CQ_WORMLAIR, "TOWN_STORY", "darkening:storyt05" },
	{ CQ_WORMLAIR, "TOWN_TAVERN", "darkening:tavown03" }, { CQ_WORMLAIR, "TOWN_WITCH", "darkening:witch05" },
	{ CQ_BUTCHERCHAMBER, "TOWN_PEGBOY", "darkening:pegboy22" }, { CQ_BUTCHERCHAMBER, "TOWN_BMAID", "darkening:bmaid09" }, { CQ_BUTCHERCHAMBER, "TOWN_SMITH", "darkening:bsmith11" },
	{ CQ_BUTCHERCHAMBER, "TOWN_DRUNK", "darkening:drunk11" }, { CQ_BUTCHERCHAMBER, "TOWN_HEALER", "darkening:healer09" }, { CQ_BUTCHERCHAMBER, "TOWN_STORY", "darkening:storyt11" },
	{ CQ_BUTCHERCHAMBER, "TOWN_TAVERN", "darkening:tavown09" }, { CQ_BUTCHERCHAMBER, "TOWN_WITCH", "darkening:witch11" },
	{ CQ_HORAZON, "TOWN_STORY", "darkening:storyt08" }, { CQ_HORAZON, "TOWN_BMAID", "darkening:bmaid07" }, { CQ_HORAZON, "TOWN_SMITH", "darkening:bsmith08" },
	{ CQ_HORAZON, "TOWN_DRUNK", "darkening:drunk08" }, { CQ_HORAZON, "TOWN_HEALER", "darkening:healer06" }, { CQ_HORAZON, "TOWN_PEGBOY", "darkening:pegboy08" },
	{ CQ_HORAZON, "TOWN_TAVERN", "darkening:tavown06" }, { CQ_HORAZON, "TOWN_WITCH", "darkening:witch08" },
	{ CQ_ANDARIEL, "TOWN_BMAID", "darkening:bmaid22" }, { CQ_ANDARIEL, "TOWN_SMITH", "darkening:bsmith06" }, { CQ_ANDARIEL, "TOWN_DRUNK", "darkening:drunk06" },
	{ CQ_ANDARIEL, "TOWN_HEALER", "darkening:healer04" }, { CQ_ANDARIEL, "TOWN_PEGBOY", "darkening:pegboy06" }, { CQ_ANDARIEL, "TOWN_STORY", "darkening:storyt06" },
	{ CQ_ANDARIEL, "TOWN_TAVERN", "darkening:tavown04" }, { CQ_ANDARIEL, "TOWN_WITCH", "darkening:witch06" },
	{ CQ_SUNLESSSEA, "TOWN_DRUNK", "darkening:drunk22" }, { CQ_SUNLESSSEA, "TOWN_BMAID", "darkening:bmaid14" }, { CQ_SUNLESSSEA, "TOWN_SMITH", "darkening:bsmith15" },
	{ CQ_SUNLESSSEA, "TOWN_HEALER", "darkening:healer14" }, { CQ_SUNLESSSEA, "TOWN_PEGBOY", "darkening:pegboy15" }, { CQ_SUNLESSSEA, "TOWN_STORY", "darkening:storyt16" },
	{ CQ_SUNLESSSEA, "TOWN_TAVERN", "darkening:tavown14" }, { CQ_SUNLESSSEA, "TOWN_WITCH", "darkening:witch16" },
	{ CQ_SHADOWFANG, "TOWN_BMAID", "darkening:bmaid15" }, { CQ_SHADOWFANG, "TOWN_SMITH", "darkening:bsmith16" }, { CQ_SHADOWFANG, "TOWN_DRUNK", "darkening:drunk16" },
	{ CQ_SHADOWFANG, "TOWN_HEALER", "darkening:healer15" }, { CQ_SHADOWFANG, "TOWN_PEGBOY", "darkening:pegboy16" }, { CQ_SHADOWFANG, "TOWN_STORY", "darkening:storyt17" },
	{ CQ_SHADOWFANG, "TOWN_TAVERN", "darkening:tavown15" }, { CQ_SHADOWFANG, "TOWN_WITCH", "darkening:witch17" },
	{ CQ_IZUAL, "TOWN_BMAID", "darkening:bmaid24" }, { CQ_IZUAL, "TOWN_SMITH", "darkening:bsmith09" }, { CQ_IZUAL, "TOWN_DRUNK", "darkening:drunk09" },
	{ CQ_IZUAL, "TOWN_HEALER", "darkening:healer07" }, { CQ_IZUAL, "TOWN_PEGBOY", "darkening:pegboy09" }, { CQ_IZUAL, "TOWN_STORY", "darkening:storyt09" },
	{ CQ_IZUAL, "TOWN_TAVERN", "darkening:tavown07" }, { CQ_IZUAL, "TOWN_WITCH", "darkening:witch09" },
	{ CQ_STRANGEMAP, "TOWN_STORY", "darkening:storyt22" }, { CQ_STRANGEMAP, "TOWN_BMAID", "darkening:bmaid20" }, { CQ_STRANGEMAP, "TOWN_SMITH", "darkening:bsmith20" },
	{ CQ_STRANGEMAP, "TOWN_HEALER", "darkening:healer19" }, { CQ_STRANGEMAP, "TOWN_PEGBOY", "darkening:pegboy20" }, { CQ_STRANGEMAP, "TOWN_TAVERN", "darkening:tavown20" },
	{ CQ_STRANGEMAP, "TOWN_WITCH", "darkening:witch21" },
	{ CQ_TREMAIN, "TOWN_STORY", "darkening:storyt03" },
	{ CQ_STRANGEMAP, "", "darkening:storyt24" }, { CQ_STRANGEMAP, "", "darkening:storyt00" },   /* Cain's, at their time (CutLineOf) */
};
int CutLineOf(const char *szLine)
{
	for (int i = 0; i < (int)(sizeof(kCutTalk) / sizeof(kCutTalk[0])); i++)
		if (!strcmp(kCutTalk[i].szLine, szLine))
			return CUT_LINE + i;
	return -1;
}
enum { SM_READ = 1, SM_URGED = 2, SM_FULL = 4 };   /* the Strange Map's nVar1, below */
const struct { int nQuest; const char *szName, *szLine; } kCutLog[] = {   /* the log: its name, and the line that began it, heard again by a click */
	{ CQ_WORMLAIR, "Lair of the Worms", "darkening:healer23" },
	{ CQ_BUTCHERCHAMBER, "The Butcher's Chamber", "darkening:pegboy21" },
	{ CQ_HORAZON, "Horazon's Sanctum", "darkening:storyt08" },
	{ CQ_ANDARIEL, "Lights in the Wood", "darkening:bmaid21" },
	{ CQ_SUNLESSSEA, "Island of the Sunless Sea", "darkening:drunk22" },
	{ CQ_SHADOWFANG, "Shadowfang", "darkening:priest05" },
	{ CQ_IZUAL, "The Fallen Angel", "darkening:bmaid24" },
	{ CQ_STRANGEMAP, "The Strange Map", "darkening:storyt22" },
	{ CQ_TREMAIN, "Tremain's Charge", "darkening:priest01" },
};
const char *CutName(int nQuest)
{
	for (const auto &l : kCutLog)
		if (l.nQuest == nQuest)
			return l.szName;
	return "";
}
/* The Darkening 2: its pack has the quests' levels */
bool CutQuestsOn()
{
	static int nOn = -1;
	if (nOn < 0)
		nOn = gpEngine->LevelIdByName("Darkening - Lair of the Worms") > 0;
	return nOn != 0;
}
void CutLine(const char *szLine)
{
	QuestMessage(szLine, szLine, !strcmp(szLine, "darkening:storyt22") ? 2 : 5);   /* his long telling of who he is, at its own speed */
}
void CutMessage(int nLine)
{
	if (nLine >= 0 && nLine < (int)(sizeof(kCutTalk) / sizeof(kCutTalk[0])))
		CutLine(kCutTalk[nLine].szLine);
}
void ErrandLog(const QuestState &tState);   /* errands.h, and the next two */
const struct ErrandInfo *ErrandOpen(const QuestState &tState, const char *szType);
const char *ErrandTitle(const QuestState &tState, const char *szType);
void CutLog(const QuestState &tState)
{
	if (!CutQuestsOn())
		return;
	for (const auto &l : kCutLog) {
		const Quest &q = tState.aCut[l.nQuest];
		const bool bMap = l.nQuest == CQ_STRANGEMAP;   /* in the log once Cain has read it */
		const char *szLine = bMap && (q.nVar1 & SM_FULL) ? "darkening:storyt24" : l.szLine;
		gpEngine->QuestLogSet(l.szName, 32 + l.nQuest, q.nActive == QUEST_ACTIVE && q.bLog && (!bMap || (q.nVar1 & SM_READ)), szLine, szLine,
		    !strcmp(szLine, "darkening:storyt22") ? 2 : 5);
	}
	ErrandLog(tState);
}

/* the talk a player is in: whose store, and the gossip menu's rows (S_StartTalk) */
struct Talk {
	unsigned int nPlayerId;
	int nStore;            /* in kStores, -1 none */
	unsigned int nNpcId;   /* the townsperson he talks to */
	int aQuestRow[24];     /* the gossip menu's quest rows: the quest's text, -1 none */
	int nGossipRow;
	unsigned int aSeed[16];   /* each townsperson's _tSeed for this visit to town */
	unsigned int nCowClicks;  /* CowSFX's sgdwCowClicks and sgnCowMsg, the player's */
	int nCowMsg;
	unsigned int dwCowUntil;  /* when the cow sound playing ends (effect_is_playing) */
	int nErrandAsked;         /* the townspeople (bits, errands.h EP_...) who have had their chance to ask a favour this visit */
};
Talk gaTalks[16];
Talk &TalkOf(unsigned int nPlayerId)
{
	for (Talk &t : gaTalks)
		if (t.nPlayerId == nPlayerId)
			return t;
	static int nNext;
	Talk &t = gaTalks[nNext++ % 16];
	memset(&t, 0, sizeof(t));
	t.nPlayerId = nPlayerId;
	t.nStore = -1;
	return t;
}
unsigned int gnSeedMix = 0x2545F491u;
/* InitTownerInfo's _tSeed: a new one per townsperson each time the player comes into town */
void TalkSeeds(unsigned int nPlayerId)
{
	Talk &t = TalkOf(nPlayerId);
	t.nErrandAsked = 0;
	for (unsigned int &n : t.aSeed) {
		gnSeedMix = gnSeedMix * 1103515245u + 12345u + nPlayerId;
		n = gnSeedMix;
	}
}
/* SetRndSeed(seed); random_(0, v): Diablo's engine.cpp AdvanceRndSeed and random_ */
int SeededRandom(unsigned int nSeed, int v)
{
	if (v <= 0)
		return 0;
	int nNext = (int)(nSeed * 0x015A4E35u + 1u);
	nNext = nNext < 0 ? -nNext : nNext;
	return v < 0xFFFF ? (nNext >> 16) % v : nNext % v;
}

/* the event whose player the store box is shown to (S_StartBoy's menu follows whether Wirt has an item for him) */
const IblisQuestEvent *gpStoreEvent;

/* S_StartBoy without boyitem: "Talk to Wirt" at 12, "Say goodbye" at 18 */
bool BoyEmpty(int nStore)
{
	return kStores[nStore].nMenu == MENU_BOY && gpStoreEvent && !StoresBoyHasItem(gpStoreEvent);
}
/* the people who trade in Diablo II's window (docs/CLASS_TREES.md): one row, "Trade", in place of "Buy ...", "Sell items" and
 * "Repair items", and Wirt's "Gamble" in place of his one item; the talk and the rest are Diablo's */
const int kTradeRow = 14;
const char *TradeKey(int nStore)
{
	if (!StoresTradeOn())
		return NULL;
	switch (kStores[nStore].nMenu) {
	case MENU_SMITH: return "darkening:ui:trade.repair";
	case MENU_WITCH: case MENU_HEALER: return "darkening:ui:trade.trade";
	case MENU_BOY: return "darkening:ui:trade.gamble";
	}
	return NULL;
}
int TalkRow(int nStore)
{
	if (TradeKey(nStore))
		return 12;
	return BoyEmpty(nStore) ? 12 : kStores[nStore].nTalkRow;
}

void ShowStore(int nStore, int nSelected)
{
	const Store &st = kStores[nStore];
	if (const char *szTrade = TradeKey(nStore)) {
		for (const MenuRow &r : st.aRows)
			if (r.szKey ? r.nRow < 10 && (r.nFlags & GOLD) == GOLD : r.nRow != 0)   /* the title and the line under it */
				gpEngine->QuestMenuLine(r.nRow, r.szKey, 0, r.szKey ? r.nFlags : IBLIS_MENU_LINE, -1);
		gpEngine->QuestMenuLine(12, st.szTalkKey, 0, C | BLUE | S, -1);
		gpEngine->QuestMenuLine(kTradeRow, szTrade, 0, C | S, -1);
		if (st.nMenu == MENU_WITCH)
			gpEngine->QuestMenuLine(18, "darkening:ui:stores.S_StartWitch.5", 0, C | S, -1);   /* "Recharge staves" */
		int nLast = 0;
		for (const MenuRow &r : st.aRows)
			if (r.szKey && r.nRow > nLast)
				nLast = r.nRow;
		for (const MenuRow &r : st.aRows)
			if (r.szKey && r.nRow == nLast)
				gpEngine->QuestMenuLine(r.nRow, r.szKey, 0, r.nFlags, -1);   /* the goodbye */
		gpEngine->QuestMenuShow(st.nMenu, 0, nSelected);
		return;
	}
	if (BoyEmpty(nStore)) {
		gpEngine->QuestMenuLine(2, "darkening:ui:stores.S_StartBoy.0", 0, C | GOLD, -1);
		gpEngine->QuestMenuLine(5, 0, 0, IBLIS_MENU_LINE, -1);
		gpEngine->QuestMenuLine(12, "darkening:ui:stores.S_StartBoy.7", 0, C | BLUE | S, -1);
		gpEngine->QuestMenuLine(18, "darkening:ui:stores.S_StartBoy.8", 0, C | S, -1);
		gpEngine->QuestMenuShow(st.nMenu, 0, nSelected);
		return;
	}
	for (const MenuRow &r : st.aRows) {
		if (!r.nFlags && !r.szKey && !r.nRow)
			continue;
		gpEngine->QuestMenuLine(r.nRow, r.szKey, 0, r.szKey ? r.nFlags : IBLIS_MENU_LINE, -1);
	}
	gpEngine->QuestMenuShow(st.nMenu, 0, nSelected);
}

/* S_StartTalk */
void ShowTalk(Talk &t, const QuestState &tState, int nSelected = -1)
{
	const Store &st = kStores[t.nStore];
	for (int &n : t.aQuestRow)
		n = -1;
	int aTexts[8], nQuests = 0;
	const char *aszNames[8];
	for (const QuestTalk &qt : kQuestTalk) {
		const Quest &q = tState.aQuests[qt.nQuest];
		int nText = QuestTalkText(st.szType, qt.szQuest);
		if (qt.nQuest == Q_MUSHROOM && !strcmp(st.szType, "TOWN_HEALER") && q.nVar1 >= 5 && q.nVar1 < 7)
			nText = 123;   /* Qtalklist[TOWN_HEALER][Q_MUSHROOM] = TEXT_MUSH3 once Adria has the mushroom */
		if (qt.nQuest == Q_MUSHROOM && !strcmp(st.szType, "TOWN_WITCH") && q.nVar1 >= 5)
			nText = -1;    /* Qtalklist[TOWN_WITCH][Q_MUSHROOM] = -1 */
		if (q.nActive == QUEST_ACTIVE && q.bLog && nText >= 0 && nQuests < 8) {
			aTexts[nQuests] = nText;
			aszNames[nQuests++] = qt.szName;
		}
	}
	for (int i = 0; CutQuestsOn() && i < (int)(sizeof(kCutTalk) / sizeof(kCutTalk[0])); i++) {
		const Quest &q = tState.aCut[kCutTalk[i].nQuest];
		if (q.nActive == QUEST_ACTIVE && q.bLog && nQuests < 8 && !strcmp(st.szType, kCutTalk[i].szType)) {
			aTexts[nQuests] = CUT_LINE + i;
			if (kCutTalk[i].nQuest == CQ_STRANGEMAP && !strcmp(st.szType, "TOWN_STORY") && (q.nVar1 & SM_FULL))
				aTexts[nQuests] = CutLineOf("darkening:storyt24");
			aszNames[nQuests++] = CutName(kCutTalk[i].nQuest);
		}
	}
	/* the Strange Map never found: Cain's cut line on Diablo, whom Diablo's own table gives no topic (the owner, 2026-12-02) */
	if (DarkeningStrangeMapOn() && !strcmp(st.szType, "TOWN_STORY") && tState.aCut[CQ_STRANGEMAP].nActive == QUEST_INIT
	    && tState.aQuests[Q_DIABLO].nActive == QUEST_ACTIVE && tState.aQuests[Q_DIABLO].bLog && nQuests < 8) {
		aTexts[nQuests] = CutLineOf("darkening:storyt00");
		aszNames[nQuests++] = "darkening:ui:quests.global.5";
	}
	const char *szErrand = nQuests < 8 ? ErrandTitle(tState, st.szType) : 0;
	if (szErrand) {
		aTexts[nQuests] = 30000;   /* errands.h ERRAND_TOPIC */
		aszNames[nQuests++] = szErrand;
	}
	int sn = nQuests > 6 ? 14 - (nQuests >> 1) : 15 - nQuests;
	const int la = nQuests > 6 ? 1 : 2;
	gpEngine->QuestMenuLine(2, st.szTalkKey, 0, C | GOLD, -1);
	gpEngine->QuestMenuLine(5, 0, 0, IBLIS_MENU_LINE, -1);
	t.nGossipRow = sn - 2;
	gpEngine->QuestMenuLine(t.nGossipRow, "darkening:ui:stores.S_StartTalk.5", 0, C | BLUE | S, -1);
	for (int i = 0; i < nQuests; i++, sn += la) {
		if (aszNames[i] == szErrand)
			gpEngine->QuestMenuText(sn, szErrand, 0, C | S, -1);
		else
			gpEngine->QuestMenuLine(sn, aszNames[i], 0, C | S, -1);
		t.aQuestRow[sn] = aTexts[i];
	}
	gpEngine->QuestMenuLine(22, "darkening:ui:stores.S_StartTalk.6", 0, C | S, -1);
	gpEngine->QuestMenuShow(MENU_GOSSIP + t.nStore, 0, nSelected);
}

#include "errands.h"
}   /* the anonymous namespace: darkening_stores.cpp asks */
/* Adria sells her own potion once her errand for it is done */
extern "C" int DarkeningAdriaBrews(unsigned int nPlayerId, int nDifficulty)
{
	QuestState tState;
	return !Errands().aIn.empty() && ReadState(nPlayerId, nDifficulty, tState) && (tState.aCut[CQ_ERRANDS].nVar1 & 1);
}
namespace {
const char *ErrandTitle(const QuestState &tState, const char *szType)
{
	const ErrandInfo *p = ErrandOpen(tState, szType);
	return p ? p->szTitle : 0;
}

/* Hellfire's S_StartHealer: Pepin heals the player as his menu opens (IS_CAST8 when he was hurt); the life is the
 * engine's ItemUser commands' (in a quest event since Iblis-Engine 0176; before it ItemUserLife answers 0) */
void HealerHeals()
{
	if (!gpEngine->ItemUserLife || !gpEngine->ItemUserHeal)
		return;
	int nLife = 0, nMaxLife = 0, nMana = 0, nMaxMana = 0;
	if (!gpEngine->ItemUserLife(&nLife, &nMaxLife, &nMana, &nMaxMana))
		return;
	if (nLife != nMaxLife)
		gpEngine->QuestSound("darkening:cast8");
	gpEngine->ItemUserHeal(nMaxLife, 0);
	int nNow = nLife;
	gpEngine->ItemUserLife(&nNow, &nMaxLife, &nMana, &nMaxMana);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "town: Pepin heals: life %d of %d, now %d", nLife, nMaxLife, nNow);
	gpEngine->Log(szLine);
}

/* the length of one of the Darkening's sounds, from its .wav's header (bytes of data over bytes a second), in ms */
unsigned int WavMillis(const char *szPath)
{
	unsigned int nSize = 0;
	const unsigned char *p = (const unsigned char *)gpEngine->ReadFile(szPath, &nSize);
	if (!p || nSize < 44 || memcmp(p, "RIFF", 4) || memcmp(p + 8, "WAVE", 4))
		return 0;
	unsigned int nRate = 0;
	for (unsigned int q = 12; q + 8 <= nSize; ) {
		const unsigned int nLen = p[q + 4] | (p[q + 5] << 8) | (p[q + 6] << 16) | ((unsigned int)p[q + 7] << 24);
		if (!memcmp(p + q, "fmt ", 4) && q + 16 <= nSize)
			nRate = p[q + 16] | (p[q + 17] << 8) | (p[q + 18] << 16) | ((unsigned int)p[q + 19] << 24);   /* bytes a second */
		else if (!memcmp(p + q, "data", 4))
			return nRate ? (unsigned int)((unsigned long long)nLen * 1000 / nRate) : 0;
		q += 8 + nLen + (nLen & 1);
	}
	return 0;
}

/* towners.cpp CowSFX: a click on a cow plays its moo (TSFX_COW1, every fourth TSFX_COW2), but not while the last one
 * plays; from the eighth click on, the player's own lines (snSFX: PS_WARR52, 49, 50 in turn) after a moo. Diablo plays
 * them at the player; here to him. */
void CowSFX(const IblisQuestEvent *pEvent)
{
	Talk &t = TalkOf(pEvent->nPlayerId);
	const unsigned int dwNow = GetTickCount();
	if (t.dwCowUntil && (int)(dwNow - t.dwCowUntil) < 0)
		return;   /* effect_is_playing(CowPlaying) */
	t.nCowClicks++;
	char szFile[96];
	const char *szSound;
	if (t.nCowClicks >= 8) {
		gpEngine->QuestSound("darkening:cow1");
		t.nCowClicks = 4;
		static const int kLines[3] = { 52, 49, 50 };
		szSound = ClassSound(pEvent->szPlayerClass, kLines[t.nCowMsg]);
		if (++t.nCowMsg >= 3)
			t.nCowMsg = 0;
		const char *szName = szSound + 10;   /* after "darkening:" */
		const char *szDir = !strncmp(szName, "rogue", 5) ? "rogue" : !strncmp(szName, "mage", 4) ? "sorceror" : !strncmp(szName, "monk", 4) ? "monk" : "warrior";
		snprintf(szFile, sizeof(szFile), "data\\global\\sfx\\darkening\\sfx\\%s\\%s.wav", szDir, szName);
	} else {
		szSound = t.nCowClicks == 4 ? "darkening:cow2" : "darkening:cow1";
		snprintf(szFile, sizeof(szFile), "data\\global\\sfx\\darkening\\sfx\\towners\\%s.wav", szSound + 10);
	}
	gpEngine->QuestSound(szSound);
	const unsigned int nMillis = WavMillis(szFile);
	t.dwCowUntil = dwNow + (nMillis ? nMillis : 1);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "town: %s clicked a cow (%u clicks): %s, %u ms", pEvent->szPlayerName, t.nCowClicks, szSound, nMillis);
	gpEngine->Log(szLine);
}

bool HasStoreBox()
{
	return gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestMenuClose) + sizeof(void *)) && gpEngine->QuestMenuShow;
}

/* TalkToTowner's quest messages before the greeting (single player's; a game with several players has them per
 * player here, as each keeps his own quests): true when one was shown, as qtextflag then keeps the store shut */
bool SmithQuestTalk(const IblisQuestEvent *pEvent);
bool HealerQuestTalk(const IblisQuestEvent *pEvent);
bool TavernQuestTalk(const IblisQuestEvent *pEvent);
bool HealerWormTalk(const IblisQuestEvent *pEvent);   /* the Lair of the Worms, below */
bool BoyButcherTalk(const IblisQuestEvent *pEvent);   /* the Butcher's Old Chamber, below */
bool StoryHorazonTalk(const IblisQuestEvent *pEvent);   /* Horazon's Sanctum, below */
bool StoryMapTalk(const IblisQuestEvent *pEvent);   /* the Strange Map, below */
bool BarmaidWoodsTalk(const IblisQuestEvent *pEvent);   /* Lights in the Wood, below */
bool BarmaidIzualTalk(const IblisQuestEvent *pEvent);   /* The Fallen Angel, below */
void WoodsWay(const QuestState &tState);
bool DrunkSeaTalk(const IblisQuestEvent *pEvent);   /* the Island of the Sunless Sea, below */
const char *PriestGossip(const IblisQuestEvent *pEvent, const char *szType);   /* Tremain's Charge, below */
bool TownerQuestTalk(const IblisQuestEvent *pEvent, const Store &st)
{
	if (!strcmp(st.szType, "TOWN_SMITH"))
		return SmithQuestTalk(pEvent);
	if (!strcmp(st.szType, "TOWN_HEALER"))
		return HealerQuestTalk(pEvent) || HealerMushroomTalk(pEvent) || HealerWormTalk(pEvent);
	if (!strcmp(st.szType, "TOWN_TAVERN"))
		return TavernQuestTalk(pEvent);
	if (!strcmp(st.szType, "TOWN_BMAID"))
		return BarmaidQuestTalk(pEvent) || BarmaidWoodsTalk(pEvent) || BarmaidIzualTalk(pEvent);
	if (!strcmp(st.szType, "TOWN_WITCH"))
		return WitchQuestTalk(pEvent);
	if (!strcmp(st.szType, "TOWN_PEGBOY"))
		return BoyButcherTalk(pEvent);
	if (!strcmp(st.szType, "TOWN_DRUNK"))
		return DrunkSeaTalk(pEvent);
	if (strcmp(st.szType, "TOWN_STORY"))
		return false;
	if (StoryHorazonTalk(pEvent))
		return true;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &qb = tState.aQuests[Q_BETRAYER];
	bool bShown = false;
	if (qb.nActive == QUEST_INIT && gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestPlayerItem) + sizeof(void *))
	    && gpEngine->QuestPlayerItem && gpEngine->QuestPlayerItem("d21", 0) > 0) {   /* PlrHasItem(IDI_LAZSTAFF) */
		gpEngine->QuestPlayerItem("d21", 1);   /* RemoveInvItem */
		qb.nVar1 = 2;
		TextMessage(23);   /* TEXT_VILE1 */
		qb.nActive = QUEST_ACTIVE;
		qb.bLog = 1;
		bShown = true;
	} else if (qb.nActive == QUEST_DONE && qb.nVar1 == 7) {
		qb.nVar1 = 8;
		TextMessage(25);   /* TEXT_VILE3 */
		tState.aQuests[Q_DIABLO].bLog = 1;
		bShown = true;
	}
	if (bShown) {
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		char szLine[160];
		snprintf(szLine, sizeof(szLine), "quests: %s: Archbishop Lazarus now active %d, var1 %d, log %d", pEvent->szPlayerName,
		    qb.nActive, qb.nVar1, qb.bLog);
		gpEngine->Log(szLine);
	}
	return bShown || StoryMapTalk(pEvent);
}

/* TalkToTowner's Griswold, single player (Diablo 1.09's towners.cpp), at most one message a talk (_tMsgSaid):
 * - the Magic Rock: once the player has seen dungeon level 4 (his _pLvlVisited, kept in difficulty 0's state) Griswold
 *   asks for it (TEXT_INFRA5, the quest active and in the log, var2 1); in a later talk, the rock carried, he takes it,
 *   the quest is done and the Empyrean Band lies below him (CreateItem(UITEM_INFRARING, _tx, _ty + 1)), TEXT_INFRA7.
 *   DevilutionX also takes level 5 as seen.
 * - the Anvil of Fury: once level 9 has been seen and the rock's quest is done or asked (rock var2 2, or active with
 *   var2 1), he asks for the anvil (TEXT_ANVIL5); later, the anvil carried, he takes it and Griswold's Edge lies below
 *   him (UITEM_GRISWOLD), TEXT_ANVIL7. DevilutionX also takes level 10 as seen. */
static bool QuestHasItem(const char *szCode)
{
	return szCode && gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestPlayerItem) + sizeof(void *)) && gpEngine->QuestPlayerItem
	    && gpEngine->QuestPlayerItem(szCode, 0) > 0;
}
static void SmithReward(const IblisQuestEvent *pEvent, const char *szItem, int nItemLevel, const char *szUnique)
{
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = szItem;
	tDrop.nItemLevel = nItemLevel;   /* the quest's level (questlist _qdlvl) */
	tDrop.nQuality = IBLIS_QUALITY_UNIQUE;
	tDrop.szUnique = szUnique;
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	if (!gpEngine->QuestDrop(&tDrop, nX, nY + 1)) {
		char szLine[120];
		snprintf(szLine, sizeof(szLine), "quests: %s could not be made", szUnique);
		gpEngine->Log(szLine);
	}
}
bool SmithQuestTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (!ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aQuests[Q_ROCK];
	Quest &qa = tState.aQuests[Q_ANVIL];
	bool bShown = false;   /* _tMsgSaid */
	if (tVisit.nVisited & (1u << 4)) {
		if (q.nVar2 == 0) {
			q.nVar2 = 1;
			q.bLog = 1;
			if (q.nActive == QUEST_INIT) {
				q.nActive = QUEST_ACTIVE;
				q.nVar1 = 1;
			}
			TextMessage(115);   /* TEXT_INFRA5 */
			bShown = true;
		}
		const char *szRock = DarkeningItemCode(IDI_ROCK);
		if (!bShown && q.nVar2 == 1 && QuestHasItem(szRock)) {
			q.nActive = QUEST_DONE;
			q.nVar2 = 2;
			q.nVar1 = 2;
			gpEngine->QuestPlayerItem(szRock, 1);   /* RemoveInvItem */
			SmithReward(pEvent, DarkeningItemCode(IDI_INFRARING), 5, "Empyrean Band");
			TextMessage(117);   /* TEXT_INFRA7 */
			bShown = true;
		}
	}
	if (tVisit.nVisited & (1u << 9)) {
		if (qa.nActive != QUEST_DONE && qa.nVar2 == 0 && !bShown
		    && (q.nVar2 == 2 || (q.nActive == QUEST_ACTIVE && q.nVar2 == 1))) {
			qa.nVar2 = 1;
			qa.bLog = 1;
			if (qa.nActive == QUEST_INIT) {
				qa.nActive = QUEST_ACTIVE;
				qa.nVar1 = 1;
			}
			TextMessage(88);   /* TEXT_ANVIL5 */
			bShown = true;
		}
		const char *szAnvil = DarkeningItemCode(IDI_ANVIL);
		if (!bShown && qa.nVar2 == 1 && QuestHasItem(szAnvil)) {
			qa.nActive = QUEST_DONE;
			qa.nVar2 = 2;
			qa.nVar1 = 2;
			gpEngine->QuestPlayerItem(szAnvil, 1);   /* RemoveInvItem */
			/* the base uniqueitems.txt gives Griswold's Edge (its Elite tier, the Darkening's tiers by Diablo's price) */
			SmithReward(pEvent, "f1f", 10, "Griswold's Edge");
			TextMessage(90);   /* TEXT_ANVIL7 */
			bShown = true;
		}
	}
	if (bShown) {
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		char szLine[200];
		snprintf(szLine, sizeof(szLine), "quests: %s: the Magic Rock active %d, var1 %d, var2 %d, log %d; the Anvil active %d, var1 %d, var2 %d, log %d",
		    pEvent->szPlayerName, q.nActive, q.nVar1, q.nVar2, q.bLog, qa.nActive, qa.nVar1, qa.nVar2, qa.bLog);
		gpEngine->Log(szLine);
	}
	return bShown;
}

/* TalkToTowner's Pepin, single player (Hellfire 1.01's towners.cpp): once the player has seen dungeon level 1 or 5,
 * his first talk tells of the poisoned water (TEXT_POISON3: the quest active, in the log, var1 1); with the quest done
 * his next gives the Ring of Truth below him (CreateItem(UITEM_TRING, _tx, _ty + 1)), TEXT_POISON5, var1 2. Diablo
 * 1.09 asks for level 1 alone. */
bool HealerQuestTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (!ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	if (!(tVisit.nVisited & ((1u << 1) | (1u << 5))))
		return false;
	Quest &q = tState.aQuests[Q_PWATER];
	if (q.nActive == QUEST_INIT) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 1;
		TextMessage(39);   /* TEXT_POISON3 */
	} else if (q.nActive == QUEST_DONE && q.nVar1 != 2) {
		q.nVar1 = 2;
		SmithReward(pEvent, DarkeningItemCode(IDI_TRING), 2, "Ring of Truth");
		TextMessage(41);   /* TEXT_POISON5 */
	} else
		return false;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s: the Poisoned Water active %d, var1 %d, log %d", pEvent->szPlayerName, q.nActive, q.nVar1, q.bLog);
	gpEngine->Log(szLine);
	return true;
}

/* TalkToTowner's Ogden, single player, at most one message a talk (_tMsgSaid):
 * - King Leoric: once the player has seen dungeon level 2 or 4, he tells of him (TEXT_KING2: var2 1, the quest in the
 *   log, active with var1 1 if it wasn't); with the quest done, his next talk (TEXT_KING4, var2 2, var1 2).
 * - Ogden's Sign: once level 3 has been seen, while the quest isn't done and he hasn't asked (var2 0), he asks for his
 *   sign (TEXT_BANNER2: var2 1, active with var1 1 if it wasn't begun, in the log); the Tavern Sign carried, he takes it,
 *   the quest is done (var1 3) and the Harlequin Crest lies below him (CreateItem(UITEM_HARCREST, _tx, _ty + 1)),
 *   TEXT_BANNER3. As Hellfire 1.01: he takes the sign whether or not he has asked (Diablo 1.09 waits for var2 1).
 * - His welcome (TEXT_INTRO, Tavown00): at every talk until the character has left the town once (Diablo marks the
 *   town visited as he leaves it, SaveLevel's _pLvlVisited[0]): here, until he has been in a dungeon level. */
bool TavernQuestTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (!ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aQuests[Q_SKELKING];
	Quest &qb = tState.aQuests[Q_LTBANNER];
	bool bShown = false;   /* _tMsgSaid */
	if ((tVisit.nVisited & ~1u) == 0) {
		TextMessage(258);   /* TEXT_INTRO */
		bShown = true;
	}
	if (tVisit.nVisited & ((1u << 2) | (1u << 4))) {
		if (q.nVar2 == 0) {
			q.nVar2 = 1;
			q.bLog = 1;
			if (q.nActive == QUEST_INIT) {
				q.nActive = QUEST_ACTIVE;
				q.nVar1 = 1;
			}
			TextMessage(1);   /* TEXT_KING2 */
			bShown = true;
		} else if (q.nActive == QUEST_DONE && q.nVar2 == 1) {
			q.nVar2 = 2;
			q.nVar1 = 2;
			TextMessage(3);   /* TEXT_KING4 */
			bShown = true;
		}
	}
	if ((tVisit.nVisited & (1u << 3)) && qb.nActive != QUEST_DONE && qb.nVar2 == 0 && !bShown) {
		qb.nVar2 = 1;
		if (qb.nActive == QUEST_INIT) {
			qb.nVar1 = 1;
			qb.nActive = QUEST_ACTIVE;
		}
		qb.bLog = 1;
		TextMessage(12);   /* TEXT_BANNER2 */
		bShown = true;
	}
	const char *szSign = DarkeningItemCode(IDI_BANNER);
	if (!bShown && QuestHasItem(szSign)) {
		qb.nActive = QUEST_DONE;
		qb.nVar1 = 3;
		gpEngine->QuestPlayerItem(szSign, 1);   /* RemoveInvItem */
		SmithReward(pEvent, "d0d", 4, "Heirloom Harlequin Crest");   /* the base uniqueitems.txt gives it */
		TextMessage(13);   /* TEXT_BANNER3 */
		bShown = true;
	}
	if (!bShown)
		return false;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s: King Leoric active %d, var1 %d, var2 %d, log %d; Ogden's Sign active %d, var1 %d, var2 %d, log %d",
	    pEvent->szPlayerName, q.nActive, q.nVar1, q.nVar2, q.bLog, qb.nActive, qb.nVar1, qb.nVar2, qb.bLog);
	gpEngine->Log(szLine);
	return true;
}

/* The Black Mushroom (quests.cpp, towners.cpp, objects.cpp, inv.cpp, items.cpp; single player). Its var1 is Diablo's
 * QS_ state: 1 the tome laid, 2 given to Adria, 3 the mushroom out of its patch, 4 picked up, 5 given to Adria, 6 the
 * brain dropped, 7 given to Pepin. Diablo keeps the quest's _qmsg (TEXT_MUSH8, then TEXT_MUSH9 or TEXT_MUSH10) and
 * puts TEXT_MUSH11 in its var2 once Adria has said it; here var2's bit 1 is "TEXT_MUSH9 said" and bit 2 "TEXT_MUSH11
 * said", and the _qmsg is worked out from them and var1 (MushroomMsg).
 * - the Fungal Tome (ResyncQuests): coming into dungeon level 9 with the quest not begun and var1 0, var1 1 and the tome
 *   in a free 5 x 5 place (SpawnQuestItem(IDI_FUNGALTM, 0, 0, 5, 1)); here, as the Golden Elixir, the place is drawn
 *   from the game's seed and the tome made once an event of the player's happens near it, once a game, while he has
 *   none and the quest isn't begun.
 * - Adria (TalkToTowner, TOWN_WITCH): the tome carried and the quest not begun, she takes it: active, in the log, var1 2,
 *   TEXT_MUSH8. Active, var1 2 to 4: the mushroom carried, she takes it (var1 5, _qmsg TEXT_MUSH10, TEXT_MUSH10); else,
 *   once, TEXT_MUSH9. Active and later: the Spectral Elixir carried, TEXT_MUSH12 and the quest done; else the brain
 *   carried, once, TEXT_MUSH11. A text keeps her store shut (qtextflag).
 * - the mushroom patch (OperateMushPatch): shut, with the player's line 13, until the quest is active with var1 2 or
 *   more; then it opens once and the Black Mushroom lies beside it (darkening_native.cpp), var1 3 (here at var1 2 only:
 *   the patch is in every game's level 9, where Diablo adds it only while the quest isn't begun).
 * - the mushroom picked up (CheckQuestItem) at var1 3: the player's line 95, var1 4.
 * - the brain (SpawnItem): with the quest active and var1 5, the next monster that isn't unique to die by the player's
 *   hand drops the Brain in place of its roll, var1 6 (DarkeningBrainOwed, from darkening_native.cpp's drop, which
 *   knows the killer since Iblis-Engine 0338).
 * - Pepin (TalkToTowner, TOWN_HEALER): active, _qmsg TEXT_MUSH10 and the brain carried: he takes it, the Spectral Elixir
 *   lies below him (SpawnQuestItem(IDI_SPECELIX, _tx, _ty + 1)), TEXT_MUSH4, var1 7.
 * - the townsfolk's "Talk to" lines (Qtalklist): Pepin's TEXT_MUSH3 from var1 5 until 7 and Adria's none from var1 5,
 *   as Diablo changes them when she takes the mushroom and he the brain.
 * - reading the tome (UseInvItem): IS_IBOOK and the player's line 29; the mushroom: line 95.
 * - the Spectral Elixir: usable once Adria has seen it (DrinkSpectralElixir, below). */
int MushroomMsg(const Quest &q)
{
	return q.nVar1 >= 5 ? 130 : (q.nVar2 & 1) ? 129 : 128;   /* TEXT_MUSH10, TEXT_MUSH9, TEXT_MUSH8 */
}

static std::set<unsigned long long> gTomesMade;   /* player id and game seed */
void TomeOwed(const IblisQuestEvent *pEvent)
{
	if (DarkeningDungeonLevelOf(pEvent->nLevelId) != 9 || !pEvent->nPlayerId)
		return;
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	const unsigned long long nKey = ((unsigned long long)pEvent->nPlayerId << 32) | nSeed;
	if (gTomesMade.count(nKey))
		return;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_MUSHROOM];
	if (q.nActive != QUEST_INIT || q.nVar1 > 1)
		return;
	if (q.nVar1 == 0) {
		q.nVar1 = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	}
	const char *szTome = DarkeningItemCode(IDI_FUNGALTM);
	if (!szTome || QuestHasItem(szTome)) {
		gTomesMade.insert(nKey);
		return;
	}
	int nX, nY;
	if (!DarkeningQuestItemSpotDiablo(pEvent->nLevelId, nSeed, pEvent->nDifficulty, 5, gbLevelSeenBefore, &nX, &nY)
	    && !DarkeningQuestItemSpot(pEvent->nLevelId, nSeed ^ 0x9E3779B9u, pEvent->nDifficulty, 5, &nX, &nY))
		return;
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = szTome;
	tDrop.nItemLevel = 9;
	if (!gpEngine->QuestDrop(&tDrop, nX, nY)) {
		if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
			char szWait[96];
			snprintf(szWait, sizeof(szWait), "quests: the Fungal Tome waits at %d,%d", nX, nY);
			gpEngine->Log(szWait);
		}
		return;
	}
	gTomesMade.insert(nKey);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "quests: the Fungal Tome made at %d,%d", nX, nY);
	gpEngine->Log(szLine);
}

bool WitchQuestTalk(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aQuests[Q_MUSHROOM];
	int nText = -1;
	const char *szTome = DarkeningItemCode(IDI_FUNGALTM), *szMushroom = DarkeningItemCode(IDI_MUSHROOM);
	if (q.nActive == QUEST_INIT && QuestHasItem(szTome)) {
		gpEngine->QuestPlayerItem(szTome, 1);   /* RemoveInvItem */
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 2;
		nText = 128;   /* TEXT_MUSH8 */
	} else if (q.nActive == QUEST_ACTIVE && q.nVar1 >= 2 && q.nVar1 <= 4) {
		if (QuestHasItem(szMushroom)) {
			gpEngine->QuestPlayerItem(szMushroom, 1);
			q.nVar1 = 5;
			nText = 130;   /* TEXT_MUSH10 */
		} else if (MushroomMsg(q) != 129) {
			q.nVar2 |= 1;
			nText = 129;   /* TEXT_MUSH9 */
		}
	} else if (q.nActive == QUEST_ACTIVE) {
		if (QuestHasItem(DarkeningItemCode(IDI_SPECELIX))) {
			nText = 132;   /* TEXT_MUSH12 */
			q.nActive = QUEST_DONE;
		} else if (QuestHasItem(DarkeningItemCode(IDI_BRAIN)) && !(q.nVar2 & 2)) {
			q.nVar2 |= 2;
			nText = 131;   /* TEXT_MUSH11 */
		}
	}
	if (nText < 0)
		return false;
	TextMessage(nText);
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s talks to Adria: text %d; the Black Mushroom now %d, var1 %d, var2 %d", pEvent->szPlayerName, nText,
	    q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
	return true;
}

bool HealerMushroomTalk(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aQuests[Q_MUSHROOM];
	const char *szBrain = DarkeningItemCode(IDI_BRAIN);
	if (q.nActive != QUEST_ACTIVE || MushroomMsg(q) != 130 || !QuestHasItem(szBrain))
		return false;
	gpEngine->QuestPlayerItem(szBrain, 1);   /* RemoveInvItem */
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = DarkeningItemCode(IDI_SPECELIX);
	tDrop.nItemLevel = 1;
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	if (!tDrop.szItem || !gpEngine->QuestDrop(&tDrop, nX, nY + 1))
		gpEngine->Log("quests: the Spectral Elixir could not be made");
	TextMessage(124);   /* TEXT_MUSH4 */
	q.nVar1 = 7;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	gpEngine->Log("quests: Pepin takes the Brain: the Spectral Elixir, TEXT_MUSH4, the Black Mushroom var1 7");
	return true;
}

/* the mushroom patch's quest side (the object event before darkening_native.cpp's): line 13 while shut, var1 3 as it opens */
void MushPatch(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_MUSHROOM];
	if (q.nActive != QUEST_ACTIVE || q.nVar1 < 2) {
		gpEngine->QuestSound(ClassSound(pEvent->szPlayerClass, 13));
		return;
	}
	if (q.nVar1 == 2) {
		q.nVar1 = 3;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		gpEngine->Log("quests: the mushroom patch opens: the Black Mushroom var1 3");
	}
}

/* SpawnItem's brain, asked by darkening_native.cpp's drop for a monster that isn't unique killed by player nPlayerId
 * (Iblis-Engine 0338): with the Black Mushroom active and var1 5, the drop is the Brain in place of its roll, var1 6 */
extern "C" __declspec(dllexport) int DarkeningBrainOwed(unsigned int nPlayerId, int nDifficulty)
{
	QuestState tState;
	if (!nPlayerId || !ReadState(nPlayerId, nDifficulty, tState))
		return 0;
	Quest &q = tState.aQuests[Q_MUSHROOM];
	if (q.nActive != QUEST_ACTIVE || q.nVar1 != 5)
		return 0;
	q.nVar1 = 6;
	WriteState(nPlayerId, nDifficulty, tState);
	gpEngine->Log("quests: the Brain in place of a monster's drop: the Black Mushroom var1 6");
	return 1;
}

/* Na-Krul (Hellfire 1.01, single player) and the story books:
 * - a story book (OperateStoryBook): its text (_oVar2) each read. On the Crypt's levels (21 and deeper) a book also makes
 *   Na-Krul's quest active and in the log, its _qmsg the book's text (kept here as var2 + 256). On level 24 the three
 *   tomes around his door (_oVar8 6, 7, 8; their text by the class, AddCryptObject) are a spell in order: 6, then 7,
 *   then 8 (OperateNakrulBook's NaKrulTomeSequence, the game's; a wrong one starts it again). The third right one, with
 *   the lever not pulled and the quest not done, says nothing and opens his door (CMD_NAKRUL: OperateNakrulLever), the
 *   quest done, Na-Krul weakened (monster_some_crypt: his armour less 50, half his life, no magic resistance: NakrulWeaken,
 *   Iblis-Engine 0340) with his death cry, and out of the log.
 * - the lever on level 24 (OperateLever): his door opens (darkening_native.cpp's lever, Devilution's OperateNakrulLever)
 *   and the quest is done, no weakening; the tomes then do nothing more.
 * - coming into level 24 with the quest done, the door is open (SyncNakrulRoom), from DarkeningQuestMapChange.
 * - his death (SpawnLoot, MT_NAKRUL): out of the log; a magic great sword, war staff and long war bow and a book of
 *   Apocalypse where he fell (DarkeningNakrulLoot). Difference: his own drop (darkening.drop) comes too; Hellfire makes
 *   these in its place.
 * - the torn notes (one each on levels 21 to 23, darkening_native.cpp's SpawnNote): picking up the third with the other
 *   two carried makes them the Reconstructed Note (CheckQuestItem: the two taken, the note in their place, here put in
 *   the inventory by QuestGiveItem) and the player's line 46; reading it (UseInvItem, IMISC_NOTE) shows text 322. */
static int NakrulBookText(const char *szClass, int nTome)
{
	static const int kText[3][4] = { { 323, 332, 329, 326 }, { 324, 333, 330, 327 }, { 325, 334, 331, 328 } };   /* War, Rog, Sor, Monk */
	if (nTome < 6 || nTome > 8)
		return -1;
	const int c = ClassBookText(szClass, 0, 1, 2, 3);
	return kText[nTome - 6][c >= 0 && c <= 3 ? c : 0];
}
static std::map<unsigned long long, int> gNakrulSequence;   /* player id and game seed: NaKrulTomeSequence */
static std::set<unsigned long long> gNakrulLever;           /* IsUberLeverActivated */
static unsigned long long GameKey(const IblisQuestEvent *pEvent)
{
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	return ((unsigned long long)pEvent->nPlayerId << 32) | nSeed;
}
void NakrulRoom(const IblisQuestEvent *pEvent)
{
	if (pEvent->nSize < (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(unsigned int))
	    || gpEngine->nSize < (int)(offsetof(IblisEngine, QuestLevelSquare) + sizeof(void *)) || !gpEngine->QuestLevelSquare)
		return;
	const int nLevel = gpEngine->LevelIdByName("Darkening - Crypt 4");
	if (nLevel <= 0)
		return;
	int aSquares[8][4];
	const int n = DarkeningQuestMapChange(nLevel, pEvent->nGameSeed, pEvent->nDifficulty, Q_NAKRUL, 1, aSquares, 8);
	for (int i = 0; i < n; i++)
		gpEngine->QuestLevelSquare(nLevel, aSquares[i][0], aSquares[i][1], aSquares[i][2], aSquares[i][3]);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "quests: Na-Krul's door open (%d squares)", n);
	gpEngine->Log(szLine);
}
/* a quest book read in an earlier game opens its area again as the player comes into its level, as Diablo keeps the
 * level as he left it: the Book of the Blind's halls (level 7, var1 set by the read), the Steel Tome's hall (level 13,
 * var1), the Mythical Book's way to the Chamber of Bone (level 6, the quest active or done) (DarkeningQuestMapChange,
 * QuestLevelSquare). Not done: the Book of the Blind's see-through region (DRLG_MRectTrans), as at the read. */
void BookMap(const IblisQuestEvent *pEvent, int nQuest)
{
	if (pEvent->nSize < (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(unsigned int))
	    || gpEngine->nSize < (int)(offsetof(IblisEngine, QuestLevelSquare) + sizeof(void *)) || !gpEngine->QuestLevelSquare)
		return;
	static int aSquares[4096][4];
	const int n = DarkeningQuestMapChange(pEvent->nLevelId, pEvent->nGameSeed, pEvent->nDifficulty, nQuest, 1, aSquares, 4096);
	for (int i = 0; i < n; i++)
		gpEngine->QuestLevelSquare(pEvent->nLevelId, aSquares[i][0], aSquares[i][1], aSquares[i][2], aSquares[i][3]);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: the %s read before: %d squares open again",
	    nQuest == Q_BLIND ? "Book of the Blind" : nQuest == Q_WARLORD ? "Steel Tome" : "Mythical Book", n);
	gpEngine->Log(szLine);
}
/* monster_some_crypt: Na-Krul's armour less 50, his maximum life halved and his life to it, no magic resistance
 * (Diablo's mMagicRes 0: magic, fire and lightning, Diablo II's stats 37, 39 and 41), and his death cry (PlayEffect 2,
 * played here to the player). Through Iblis-Engine 0340's QuestMonsterStat; his row and its unique's. */
void NakrulWeaken(const IblisQuestEvent *pEvent)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestMonsterStat) + sizeof(void *)) || !gpEngine->QuestMonsterStat)
		return;
	const int nLevel = gpEngine->LevelIdByName("Darkening - Crypt 4");
	int nWeakened = 0;
	for (const char *szRow : { "Na-Krul", "Na-Krul (2)" }) {
		nWeakened += gpEngine->QuestMonsterStat(nLevel, szRow, 31, -50, IBLIS_STAT_ADD);   /* armorclass */
		gpEngine->QuestMonsterStat(nLevel, szRow, 7, 50, IBLIS_STAT_PERCENT);              /* maxhp */
		gpEngine->QuestMonsterStat(nLevel, szRow, 6, 7, IBLIS_STAT_COPY);                  /* hitpoints = maxhp */
		for (int nStat : { 37, 39, 41 })                                                   /* magic, fire, lightning */
			gpEngine->QuestMonsterStat(nLevel, szRow, nStat, 0, IBLIS_STAT_SET);
	}
	gpEngine->QuestSound("darkening:nakruld1");
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "quests: Na-Krul weakened (%d)", nWeakened);
	gpEngine->Log(szLine);
}

void StoryBook(const IblisQuestEvent *pEvent)
{
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	int nVar2 = 0, nVar8 = 0;
	if (!DarkeningObjectVars(pEvent->nLevelId, nSeed, pEvent->nDifficulty, nX, nY, pEvent->szObject, &nVar2, &nVar8))
		return;
	const int nDlvl = DarkeningDungeonLevelOf(pEvent->nLevelId);
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_NAKRUL];
	int nText = nVar2;
	if (nVar8 != 0 && nDlvl == 24) {
		nText = NakrulBookText(pEvent->szPlayerClass, nVar8);
		const unsigned long long nKey = GameKey(pEvent);
		if (!gNakrulLever.count(nKey) && q.nActive != QUEST_DONE) {
			int &nSeq = gNakrulSequence[nKey];   /* OperateNakrulBook */
			bool bOpen = false;
			if (nVar8 == 6)
				nSeq = 1;
			else if (nVar8 == 7)
				nSeq = nSeq == 1 ? 2 : 0;
			else if (nVar8 == 8) {
				bOpen = nSeq == 2;
				if (!bOpen)
					nSeq = 0;
			}
			if (bOpen) {   /* CMD_NAKRUL: the door, the quest done, Na-Krul out of the log */
				q.nActive = QUEST_DONE;
				q.bLog = 0;
				WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
				SendLog(tState);
				NakrulRoom(pEvent);
				NakrulWeaken(pEvent);
				gpEngine->Log("quests: Na-Krul's tomes read in order: his door opens, his quest done");
				return;
			}
		}
	} else if (nDlvl >= 21) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		if (nVar2 >= 256 && nVar2 < 512)
			q.nVar2 = (unsigned char)(nVar2 - 256);
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
	}
	if (nText > 0)
		TextMessage(nText);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: a story book read on level %d: text %d (tome %d)", nDlvl, nText, nVar8);
	gpEngine->Log(szLine);
}
void NakrulLever(const IblisQuestEvent *pEvent)
{
	if (DarkeningDungeonLevelOf(pEvent->nLevelId) != 24)
		return;
	gNakrulLever.insert(GameKey(pEvent));
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aQuests[Q_NAKRUL].nActive == QUEST_DONE)
		return;
	tState.aQuests[Q_NAKRUL].nActive = QUEST_DONE;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	gpEngine->Log("quests: Na-Krul's lever pulled: his quest done");
}
void NakrulKill(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (pEvent->nPlayerId && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState)) {
		tState.aQuests[Q_NAKRUL].bLog = 0;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
	}
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	IblisMonsterDrop aDrops[4];
	DarkeningDropFor(pEvent->nPlayerId);   /* his uniques once (DarkeningUniqueTaken) */
	const int n = DarkeningNakrulLoot(aDrops, 4, nSeed ^ pEvent->nUnitId, pEvent->nDifficulty);
	DarkeningDropFor(0);
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	int nMade = 0;
	for (int i = 0; i < n; i++)
		nMade += gpEngine->QuestDrop(&aDrops[i], nX, nY) ? 1 : 0;
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: Na-Krul dead: out of the log; %d of %d of his items made at %d,%d", nMade, n, nX, nY);
	gpEngine->Log(szLine);
}
bool TornNotes(const IblisQuestEvent *pEvent)
{
	const char *aszNotes[3] = { DarkeningItemCode(IDI_NOTE1), DarkeningItemCode(IDI_NOTE2), DarkeningItemCode(IDI_NOTE3) };
	bool bNote = false;
	for (const char *sz : aszNotes)
		bNote |= sz && !_stricmp(pEvent->szItem, sz);
	if (!bNote)
		return false;
	for (const char *sz : aszNotes)
		if (!QuestHasItem(sz))
			return true;   /* not all three yet */
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestGiveItem) + sizeof(void *)) || !gpEngine->QuestGiveItem)
		return true;
	for (const char *sz : aszNotes)
		gpEngine->QuestPlayerItem(sz, 1);   /* RemoveInvItem */
	IblisGiveItem tNote = {};
	tNote.nSize = sizeof(tNote);
	tNote.szItem = DarkeningItemCode(IDI_FULLNOTE);
	tNote.nItemLevel = 16;
	tNote.nQuality = IBLIS_QUALITY_NORMAL;
	tNote.bIdentified = 1;
	const bool bGiven = tNote.szItem && gpEngine->QuestGiveItem(&tNote);
	SoundLater(ClassSound(pEvent->szPlayerClass, 46), 10);
	gpEngine->Log(bGiven ? "quests: the torn notes made the Reconstructed Note" : "quests: the Reconstructed Note could not be given");
	return true;
}

/* The Cornerstone of the World (Hellfire 1.01's InvPutItem, single player): an item put on the cornerstone of dungeon level
 * 21 (the square of its piece 317) shows text 296, and the quest is done, out of the log (it is never put in): here the
 * square clicked (Iblis-Engine 0339), where Hellfire puts an item clicked within a square of the player. Not done:
 * Hellfire keeps that item for every later game and character (CornerstoneSave, in the registry) and puts it back on
 * the stone (CornerstoneLoad); keeping an item between games needs the engine. */
bool CornerstoneDrop(const IblisQuestEvent *pEvent)
{
	if (DarkeningDungeonLevelOf(pEvent->nLevelId) != 21 || pEvent->nSize < (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(unsigned int)))
		return false;
	int nStoneX, nStoneY;
	if (!DarkeningCornerstone(pEvent->nLevelId, pEvent->nGameSeed, &nStoneX, &nStoneY))
		return false;
	int nX, nY;
	DropSquare(pEvent, &nX, &nY);
	if (nX != nStoneX || nY != nStoneY) {
		char szMiss[100];
		snprintf(szMiss, sizeof(szMiss), "quests: %s put down on square %d,%d, not the Cornerstone's (%d,%d)", pEvent->szItem ? pEvent->szItem : "an item",
		    nX, nY, nStoneX, nStoneY);
		gpEngine->Log(szMiss);
		return false;
	}
	QuestState tState;
	if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState)) {
		tState.aQuests[Q_CORNSTN].nActive = QUEST_DONE;
		tState.aQuests[Q_CORNSTN].bLog = 0;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	}
	TextMessage(296);
	CornerstoneHeld(pEvent->nGameSeed) = pEvent->nUnitId;
	const int bKept = CornerstoneKeeps() ? gpEngine->QuestItemKeep(kCornerstoneKey, pEvent->nUnitId) : 0;
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s put %s on the Cornerstone (%d,%d): text 296; kept for later games %s", pEvent->szPlayerName,
	    pEvent->szItem, nStoneX, nStoneY, bKept ? "yes" : "no");
	gpEngine->Log(szLine);
	return true;
}

/* The Cornerstone's item kept between games (Hellfire 1.01: CornerstoneSave writes CornerStone.item to the registry when
 * the game is saved, for every character; CornerstoneLoad, the first time a game loads level 21, takes away an item
 * lying on the stone and lays the kept one there). Here through Iblis-Engine 0345: kept in the save folder as soon as it
 * changes (an item put on the stone, or the stone's item picked up), laid on the stone's square the first time a game
 * comes into level 21. Differences: Hellfire keeps it only when the game is saved (Diablo II saves on leaving, so the
 * same unless the game ends abnormally); an item already lying on the stone's square isn't taken away. */
extern const char kCornerstoneKey[] = "iblis-darkening.cornerstone";
bool CornerstoneKeeps()
{
	return gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestItemLay) + sizeof(void *)) && gpEngine->QuestItemKeep && gpEngine->QuestItemLay;
}
/* the stone's item in a game (its unit id), and whether the game has laid the kept one yet: a few games at once */
struct CornerstoneGame {
	unsigned int nSeed, nItem;
	bool bLaid;
};
CornerstoneGame gaCornerstone[16];
CornerstoneGame &CornerstoneFor(unsigned int nSeed)
{
	for (CornerstoneGame &t : gaCornerstone)
		if (t.bLaid && t.nSeed == nSeed)
			return t;
	static int nNext;
	CornerstoneGame &t = gaCornerstone[nNext++ & 15];
	t.nSeed = nSeed;
	t.nItem = 0;
	t.bLaid = false;
	return t;
}
unsigned int &CornerstoneHeld(unsigned int nSeed)
{
	CornerstoneGame &t = CornerstoneFor(nSeed);
	t.bLaid = true;
	return t.nItem;
}
void CornerstoneEnter(const IblisQuestEvent *pEvent)
{
	if (!CornerstoneKeeps() || DarkeningDungeonLevelOf(pEvent->nLevelId) != 21
	    || pEvent->nSize < (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(unsigned int)))
		return;
	CornerstoneGame &t = CornerstoneFor(pEvent->nGameSeed);
	if (t.bLaid)
		return;
	t.bLaid = true;
	int nStoneX, nStoneY;
	if (!DarkeningCornerstone(pEvent->nLevelId, pEvent->nGameSeed, &nStoneX, &nStoneY))
		return;
	const int nMade = gpEngine->QuestItemLay(kCornerstoneKey, nStoneX, nStoneY);
	t.nItem = nMade > 1 ? (unsigned int)nMade : 0;
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: the Cornerstone's kept item %s (%d,%d)", nMade > 1 ? "laid" : nMade == 1 ? "kept for its room" : "none",
	    nStoneX, nStoneY);
	gpEngine->Log(szLine);
}
/* InvGetItem and AutoGetItem on level 21: the item on the stone's square picked up, the stone has none */
void CornerstonePickup(const IblisQuestEvent *pEvent)
{
	if (!CornerstoneKeeps() || DarkeningDungeonLevelOf(pEvent->nLevelId) != 21
	    || pEvent->nSize < (int)(offsetof(IblisQuestEvent, nTargetY) + sizeof(int)))
		return;
	int nStoneX, nStoneY, nX, nY;
	if (!DarkeningCornerstone(pEvent->nLevelId, pEvent->nGameSeed, &nStoneX, &nStoneY))
		return;
	DropSquare(pEvent, &nX, &nY);   /* since 0345 a pickup's target is where the item lay */
	unsigned int &nHeld = CornerstoneHeld(pEvent->nGameSeed);
	/* the stone's own item: the one put down on it in this game, or the kept one laid back on it (Iblis-Engine 0351's
	 * QuestItemLaid: Diablo II lays an item on the nearest free sub-tile, and the stone blocks its own square, so the
	 * kept scroll lay four squares off it, seen 2026-12-13). An engine without 0351 has only the square: on the stone's
	 * or beside it. */
	const bool bLaidKnown = gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestItemLaid) + sizeof(void *)) && gpEngine->QuestItemLaid;
	const unsigned int nLaid = bLaidKnown ? gpEngine->QuestItemLaid(kCornerstoneKey) : 0;
	const bool bOwn = (nHeld && nHeld == pEvent->nUnitId) || (nLaid && nLaid == pEvent->nUnitId);
	const bool bNear = abs(nX - nStoneX) <= 2 && abs(nY - nStoneY) <= 2;
	if (!bOwn && (bLaidKnown || !bNear))
		return;
	nHeld = 0;
	gpEngine->QuestItemKeep(kCornerstoneKey, 0);
	gpEngine->Log("quests: the Cornerstone's item picked up: none kept");
}

/* Ogden's Sign on dungeon level 4, as ResyncQuests has it each time the level is loaded: Banner1's pieces over Banner2's
 * as far as the quest's var1 goes (1 the corner, from the start; 2 Snotspill's half too; 3 the whole piece), and as
 * M_DoTalk and MAI_SnotSpil open them; the squares from DarkeningQuestMapChange, sent with QuestLevelSquare (Iblis-Engine
 * 0161), so they hold for the game's copy of the level. Not done: the doors and objects ObjChangeMap adds there, and the
 * see-through region of Snotspill's half (DRLG_MRectTrans, TransVal 9). */
void BannerObjects(const IblisQuestEvent *pEvent, int nLevel, int nVar1);
extern "C" int DarkeningQuestMapObjects(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nQuest, int nStage, int (*aObjects)[3],
    int nMax);   /* darkening_native.cpp */
void BannerMap(const IblisQuestEvent *pEvent, int nVar1)
{
	if (pEvent->nSize < (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(unsigned int))
	    || gpEngine->nSize < (int)(offsetof(IblisEngine, QuestLevelSquare) + sizeof(void *)) || !gpEngine->QuestLevelSquare)
		return;
	const int nLevel = gpEngine->LevelIdByName("Darkening - Cathedral 4");
	if (nLevel <= 0)
		return;
	static int aSquares[4096][4];
	const int n = DarkeningQuestMapChange(nLevel, pEvent->nGameSeed, pEvent->nDifficulty, Q_LTBANNER, nVar1 < 1 ? 1 : nVar1, aSquares, 4096);
	for (int i = 0; i < n; i++)
		gpEngine->QuestLevelSquare(nLevel, aSquares[i][0], aSquares[i][1], aSquares[i][2], aSquares[i][3]);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: Ogden's Sign's level 4 at var1 %d: %d squares", nVar1 < 1 ? 1 : nVar1, n);
	gpEngine->Log(szLine);
	BannerObjects(pEvent, nLevel, nVar1);
}

/* the doors and lights ObjChangeMap adds as each stage opens (AddL1Objs; DarkeningQuestMapObjects), once a game for each
 * stage: Diablo's lie in its saved level, so a later game has those of the stages already reached (Iblis-Engine 0348's
 * QuestObjectAdd). The event is on level 4, whose squares they are. */
void BannerObjects(const IblisQuestEvent *pEvent, int nLevel, int nVar1)
{
	if (pEvent->nLevelId != nLevel || gpEngine->nSize < (int)(offsetof(IblisEngine, QuestObjectAdd) + sizeof(void *)) || !gpEngine->QuestObjectAdd)
		return;
	static struct {
		unsigned int nSeed;
		int nStage;
	} aGames[16];
	static int nNext;
	int k = 0;
	while (k < 16 && !(aGames[k].nStage && aGames[k].nSeed == pEvent->nGameSeed))
		k++;
	if (k == 16) {
		k = nNext++ & 15;
		aGames[k].nSeed = pEvent->nGameSeed;
		aGames[k].nStage = 1;
	}
	static const char *const kNames[3] = { "darkening:l1light", "darkening:l1ldoor", "darkening:l1rdoor" };
	static int aObjects[512][3];
	for (int nStage = aGames[k].nStage + 1; nStage <= 3 && nStage <= nVar1; nStage++) {
		const int n = DarkeningQuestMapObjects(nLevel, pEvent->nGameSeed, pEvent->nDifficulty, Q_LTBANNER, nStage, aObjects, 512);
		int nMade = 0;
		for (int i = 0; i < n; i++)
			nMade += gpEngine->QuestObjectAdd(kNames[aObjects[i][2]], aObjects[i][0], aObjects[i][1]);
		aGames[k].nStage = nStage;
		char szLine[100];
		snprintf(szLine, sizeof(szLine), "quests: Ogden's Sign stage %d: %d of %d doors and lights", nStage, nMade, n < 0 ? 0 : n);
		gpEngine->Log(szLine);
	}
}

/* a monster that talks first, its "(talking)" row clicked (monster.cpp M_DoTalk, single player): its text in Diablo's
 * box with its speech, what the text does to its quest, and, once the talk is over, its row swapped for the fighting
 * one where it stands (darkening_native.cpp's DarkeningMonsterTalk has its Diablo state). Gharbad the Weak: TEXT_GARBUD1
 * makes his quest active, every talk puts it in the log (as M_DoTalk does), TEXT_GARBUD2 leaves his gift beside him
 * (SpawnItem: his drop, once a character: var1 1), and after TEXT_GARBUD4 he fights. Kept per character: in a later game
 * he waits to talk again. */
static const char kTalking[] = " (talking)";
static bool IsTalkingRow(const char *szMonster)
{
	const size_t n = szMonster ? strlen(szMonster) : 0, k = sizeof(kTalking) - 1;
	return n > k && !_stricmp(szMonster + n - k, kTalking);
}
void MonsterTalk(const IblisQuestEvent *pEvent)
{
	gpEngine->QuestTalkTaken();
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	if (IsMonster(pEvent->szMonster, "Lachdanan")) {
		QuestState tVeil;
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tVeil)) {
			Quest &q = tVeil.aQuests[Q_VEIL];
			if (q.nActive == QUEST_DONE) {   /* laid to rest in an earlier game: he lies at rest again, saying nothing */
				gpEngine->QuestMonsterSwap(pEvent->nLevelId, pEvent->szMonster, "Lachdanan");
				if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestMonsterKill) + sizeof(void *)) && gpEngine->QuestMonsterKill)
					gpEngine->QuestMonsterKill(pEvent->nLevelId, "Lachdanan", 0);
				return;
			}
			/* TalktoMonster: the Golden Elixir carried, he takes it (RemoveInvItem) and his next text is TEXT_VEIL11 */
			const char *szElixir = DarkeningItemCode(IDI_GLDNELIX);
			if (q.nActive == QUEST_ACTIVE && szElixir && gpEngine->QuestPlayerItem && gpEngine->QuestPlayerItem(szElixir, 0) > 0
			    && DarkeningMonsterSetTalk(pEvent->nLevelId, nSeed, pEvent->nDifficulty, pEvent->nUnitId, pEvent->szMonster, nX, nY, 83)) {
				gpEngine->QuestPlayerItem(szElixir, 1);
				gpEngine->Log("quests: Lachdanan takes the Golden Elixir");
			}
		}
	}
	if (IsMonster(pEvent->szMonster, "Snotspill")) {
		QuestState tBanner;
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tBanner)) {
			Quest &q = tBanner.aQuests[Q_LTBANNER];
			if (q.nVar1 == 3) {   /* MAI_SnotSpil: TEXT_BANNER11 with var1 3 (Ogden has the sign): no talk, he fights */
				char szRow[128];
				snprintf(szRow, sizeof(szRow), "%.*s", (int)(strlen(pEvent->szMonster) - (sizeof(kTalking) - 1)), pEvent->szMonster);
				gpEngine->QuestMonsterSwap(pEvent->nLevelId, pEvent->szMonster, szRow);
				gpEngine->Log("quests: Snotspill, Ogden's Sign at var1 3: he fights");
				return;
			}
			/* TalktoMonster: var1 2 and the Tavern Sign carried: he takes it, the quest is done, his next text TEXT_BANNER12 */
			const char *szSign = DarkeningItemCode(IDI_BANNER);
			if (q.nActive != QUEST_DONE && q.nVar1 == 2 && QuestHasItem(szSign)
			    && DarkeningMonsterSetTalk(pEvent->nLevelId, nSeed, pEvent->nDifficulty, pEvent->nUnitId, pEvent->szMonster, nX, nY, 22)) {
				gpEngine->QuestPlayerItem(szSign, 1);
				q.nActive = QUEST_DONE;
				WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tBanner);
				gpEngine->Log("quests: Snotspill takes the Tavern Sign: Ogden's Sign done");
			}
		}
	}
	int nNext = 0;
	const int nText = DarkeningMonsterTalk(pEvent->nLevelId, nSeed, pEvent->nDifficulty, pEvent->nUnitId, pEvent->szMonster, nX, nY, &nNext);
	char szLine[200];
	snprintf(szLine, sizeof(szLine), "quests: %s talks to %s: text %d, next %d", pEvent->szPlayerName, pEvent->szMonster, nText, nNext);
	gpEngine->Log(szLine);
	if (nText <= 0)
		return;
	TextMessage(nText);
	QuestState tState;
	if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState)) {
		if (IsMonster(pEvent->szMonster, "Gharbad the Weak")) {
			Quest &q = tState.aQuests[Q_GARBUD];
			if (nText == 144 && q.nActive == QUEST_INIT)   /* TEXT_GARBUD1 */
				q.nActive = QUEST_ACTIVE;
			q.bLog = 1;
			if (nText == 145 && q.nVar1 == 0) {   /* TEXT_GARBUD2: his gift */
				IblisMonsterDrop tDrop = {};
				tDrop.nSize = sizeof(tDrop);
				tDrop.szMonster = "Gharbad the Weak";
				tDrop.nLevel = 4;
				tDrop.nBaseLevel = 4;
				tDrop.nDifficulty = pEvent->nDifficulty;
				tDrop.bUnique = 1;
				tDrop.nLevelId = pEvent->nLevelId;
				tDrop.nSeed = nSeed ^ pEvent->nUnitId;
				if (DarkeningMonsterDropFor(&tDrop) && (tDrop.szItem || tDrop.nGold)) {
					gpEngine->QuestDrop(&tDrop, nX + 1, nY + 1);
					snprintf(szLine, sizeof(szLine), "quests: Gharbad's gift: %s %s", tDrop.szItem ? tDrop.szItem : "gold",
					    tDrop.szUnique ? tDrop.szUnique : "");
					gpEngine->Log(szLine);
				}
				q.nVar1 = 1;
			}
		}
		if (IsMonster(pEvent->szMonster, "Lachdanan")) {   /* M_DoTalk's Lachdanan */
			Quest &q = tState.aQuests[Q_VEIL];
			if (nText == 81 && q.nActive != QUEST_DONE) {   /* TEXT_VEIL9 */
				q.nActive = QUEST_ACTIVE;
				q.bLog = 1;
			}
			if (nText == 83) {   /* TEXT_VEIL11: the Veil of Steel beside him (SpawnUnique, once), then MAI_Lachdanan's end */
				if (!(q.nVar2 & 1)) {
					IblisMonsterDrop tDrop = {};
					tDrop.nSize = sizeof(tDrop);
					tDrop.nDifficulty = pEvent->nDifficulty;
					tDrop.szItem = "f0e";   /* the base uniqueitems.txt gives it (its Elite tier) */
					tDrop.nItemLevel = 14;
					tDrop.nQuality = IBLIS_QUALITY_UNIQUE;
					tDrop.szUnique = "Heirloom Veil of Steel";
					if (gpEngine->QuestDrop(&tDrop, nX + 1, nY + 1)) {
						q.nVar2 |= 1;
						gpEngine->Log("quests: the Veil of Steel made beside Lachdanan");
					}
				}
				q.nActive = QUEST_DONE;   /* MAI_Lachdanan: the quest done and M_StartKill(i, -1) */
			}
		}
		if (IsMonster(pEvent->szMonster, "Snotspill")) {
			Quest &q = tState.aQuests[Q_LTBANNER];
			if (nText == 20 && q.nVar1 < 2) {   /* TEXT_BANNER10, once: his half opens (ObjChangeMap), var1 2, active */
				q.nVar1 = 2;
				if (q.nActive == QUEST_INIT)
					q.nActive = QUEST_ACTIVE;
				BannerMap(pEvent, 2);
			}
			if (nText == 22) {   /* TEXT_BANNER12: once said, the whole piece opens (MAI_SnotSpil's ObjChangeMap), var1 3 */
				q.nVar1 = 3;
				BannerMap(pEvent, 3);
			}
		}
		if (IsMonster(pEvent->szMonster, "Warlord of Blood") && nText == 110)   /* TEXT_WARLRD9: M_DoTalk's var1 2 */
			tState.aQuests[Q_WARLORD].nVar1 = 2;
		if (IsMonster(pEvent->szMonster, "Zhar the Mad") && nText == 148) {   /* TEXT_ZHAR1, once (MFLAG_QUEST_COMPLETE: var1) */
			Quest &q = tState.aQuests[Q_ZHAR];
			if (q.nVar1 == 0) {
				q.nActive = QUEST_ACTIVE;
				q.bLog = 1;
				/* CreateTypeItem(_mx + 1, _my + 1, FALSE, ITYPE_MISC, IMISC_BOOK): a book beside him, of dungeon level 8 */
				IblisMonsterDrop tDrop = {};
				tDrop.nSize = sizeof(tDrop);
				tDrop.nDifficulty = pEvent->nDifficulty;
				tDrop.nLevelId = pEvent->nLevelId;
				if (DarkeningTypeItemFor(&tDrop, 8, nSeed ^ pEvent->nUnitId, 0, 0 /* ITYPE_MISC */, 24 /* IMISC_BOOK */) && tDrop.szItem
				    && gpEngine->QuestDrop(&tDrop, nX + 1, nY + 1)) {
					snprintf(szLine, sizeof(szLine), "quests: Zhar's book: %s %s %s", tDrop.szItem, tDrop.szPrefix ? tDrop.szPrefix : "",
					    tDrop.szSuffix ? tDrop.szSuffix : "");
					gpEngine->Log(szLine);
				}
				q.nVar1 = 1;
			}
		}
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
	}
	if (nNext == 0) {   /* the talk is over: it fights */
		char szRow[128];
		snprintf(szRow, sizeof(szRow), "%.*s", (int)(strlen(pEvent->szMonster) - (sizeof(kTalking) - 1)), pEvent->szMonster);
		gpEngine->QuestMonsterSwap(pEvent->nLevelId, pEvent->szMonster, szRow);
		/* Lachdanan, given the Elixir, dies at peace: no killer, his treasure dropped (MonstStartKill's SpawnItem) */
		if (nText == 83 && IsMonster(pEvent->szMonster, "Lachdanan")
		    && gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestMonsterKill) + sizeof(void *)) && gpEngine->QuestMonsterKill)
			gpEngine->QuestMonsterKill(pEvent->nLevelId, szRow, 1);
	}
}

/* quests.cpp ResyncQuests, single player: coming into dungeon level 15 with Lachdanan's quest active (var1 0) sets var1 1
 * and lays the Golden Elixir in a free 5 x 5 place of the level (SpawnQuestItem(IDI_GLDNELIX, 0, 0, 5, 1)). Here the
 * place is drawn from the game's seed, and the elixir is made once an event of the player's happens within QuestDrop's
 * reach of it (as the Optic Amulet), once a game, while he has none and the quest isn't done. */
static std::set<unsigned long long> gElixirsMade;   /* player id and game seed */
void ElixirOwed(const IblisQuestEvent *pEvent)
{
	if (DarkeningDungeonLevelOf(pEvent->nLevelId) != 15)
		return;
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	const unsigned long long nKey = ((unsigned long long)pEvent->nPlayerId << 32) | nSeed;
	if (gElixirsMade.count(nKey))
		return;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_VEIL];
	if (q.nActive != QUEST_ACTIVE)
		return;
	if (q.nVar1 == 0) {
		q.nVar1 = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	}
	const char *szElixir = DarkeningItemCode(IDI_GLDNELIX);
	if (!szElixir || QuestHasItem(szElixir)) {
		gElixirsMade.insert(nKey);
		return;
	}
	int nX, nY;
	if (!DarkeningQuestItemSpotDiablo(pEvent->nLevelId, nSeed, pEvent->nDifficulty, 5, gbLevelSeenBefore, &nX, &nY)
	    && !DarkeningQuestItemSpot(pEvent->nLevelId, nSeed, pEvent->nDifficulty, 5, &nX, &nY))
		return;
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = szElixir;
	tDrop.nItemLevel = 15;
	if (!gpEngine->QuestDrop(&tDrop, nX, nY)) {
		if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
			char szWait[96];
			snprintf(szWait, sizeof(szWait), "quests: the Golden Elixir waits at %d,%d", nX, nY);
			gpEngine->Log(szWait);
		}
		return;
	}
	gElixirsMade.insert(nKey);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "quests: the Golden Elixir made at %d,%d", nX, nY);
	gpEngine->Log(szLine);
}

/* King Leoric's Tomb (SL_SKELKING, dungeon level 3's set level): LoadSetMap makes the quest active (var1 1) as the
 * player comes in, and LoadGameLevel plays Leoric's USFX_SKING1 while it is; CheckQuestKill ends it when he dies, with
 * the player's PS_WARR82. */
void LeoricEvent(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!pEvent->nPlayerId || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_SKELKING];
	if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
		if (q.nActive == QUEST_INIT) {
			q.nActive = QUEST_ACTIVE;
			q.nVar1 = 1;
		}
		if (q.nActive == QUEST_ACTIVE)
			gpEngine->QuestSound("darkening:sking01");
	} else {
		if (q.nActive == QUEST_DONE)
			return;
		q.nActive = QUEST_DONE;
		SoundLater(ClassSound(pEvent->szPlayerClass, 82), 30);
	}
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s: King Leoric active %d, var1 %d (%s)", pEvent->szPlayerName, q.nActive, q.nVar1,
	    pEvent->nEvent == IBLIS_QUEST_ENTER ? "the tomb entered" : "Leoric dead");
	gpEngine->Log(szLine);
}

/* the Poisoned Water Supply (SL_POISONWATER, dungeon level 2's set level): LoadSetMap makes the quest active as the
 * player comes in; CheckQuests ends it once every monster there is dead (nummonsters back to the players' four), with
 * IS_QUESTDN. Counted here from the level's kills in the game against the monsters Diablo placed there. Not done: the
 * clean water's palette (L3pwater.pal, faded in over 32 frames), the town's well (T_FillTile 342 to 71). */
static std::map<unsigned long long, int> &PoisonKills()
{
	static std::map<unsigned long long, int> aKills;
	return aKills;
}
static bool IsPoisonWater(int nLevelId)
{
	return nLevelId > 0 && gpEngine->LevelIdByName("Darkening - Poisoned Water Supply") == nLevelId;
}
void PoisonWaterEvent(const IblisQuestEvent *pEvent)
{
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aQuests[Q_PWATER].nActive != QUEST_INIT)
			return;
		tState.aQuests[Q_PWATER].nActive = QUEST_ACTIVE;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		return;
	}
	const unsigned long long nKey = ((unsigned long long)(unsigned)pEvent->nLevelId << 32) | nSeed;
	const int nKills = ++PoisonKills()[nKey];
	const int nPlaced = DarkeningLevelMonsters(pEvent->nLevelId, nSeed, pEvent->nDifficulty);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: the Poisoned Water: %d of %d monsters dead", nKills, nPlaced);
	gpEngine->Log(szLine);
	if (!pEvent->nPlayerId || nPlaced < 0 || nKills < nPlaced)
		return;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aQuests[Q_PWATER].nActive != QUEST_ACTIVE)
		return;
	tState.aQuests[Q_PWATER].nActive = QUEST_DONE;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	gpEngine->QuestSound("darkening:questdon");
	gpEngine->Log("quests: the Poisoned Water done");
}

/* Lair of the Worms (a cut quest, The Darkening 2's; rules/darkening/cut_quests.json Q_WORMLAIR). Once the player has seen dungeon
 * level 9 Pepin tells him of the worms in the cellar of the house opposite his own (healer23): the quest active, in the log, and
 * its door open (the town's exit 6). While worms are left Pepin fears them (healer24, in his talk). The cellar's worms all dead,
 * the player says so (his line 81, recorded and never used) and the quest is done; Pepin's next talk thanks him (healer25), var1 2.
 * The chest in the far nest gives the Heartsblood Pendant once a difficulty, var2 1. The worms are there again in every game. */
static bool IsWormLair(int nLevelId)
{
	return nLevelId > 0 && gpEngine->LevelIdByName("Darkening - Lair of the Worms") == nLevelId;
}
void WormDoor(const QuestState &tState)
{
	if (!CutQuestsOn() || tState.aCut[CQ_WORMLAIR].nActive == QUEST_INIT)
		return;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram"), nLair = gpEngine->LevelIdByName("Darkening - Lair of the Worms");
	gpEngine->ExitSet(nTown, 6, nLair);
	gpEngine->ExitSet(nLair, 0, nTown);
}
static void WormState(const IblisQuestEvent *pEvent, const QuestState &tState, const char *szWhat)
{
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	const Quest &q = tState.aCut[CQ_WORMLAIR];
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s: Lair of the Worms: %s: active %d, var1 %d, var2 %d", pEvent->szPlayerName, szWhat, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
bool HealerWormTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (!CutQuestsOn() || !ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_WORMLAIR];
	if (q.nActive == QUEST_INIT && (tVisit.nVisited & (1u << 9))) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 1;
		CutLine("darkening:healer23");
	} else if (q.nActive == QUEST_DONE && q.nVar1 != 2) {
		q.nVar1 = 2;
		CutLine("darkening:healer25");
	} else
		return false;
	WormState(pEvent, tState, "Pepin");
	WormDoor(tState);
	return true;
}
static const char *CutVoice(const char *szClass, int nLine);   /* below */
/* who has been in the cellar, by game (the level and the game's seed, as PoisonKills) */
static std::map<unsigned long long, std::set<unsigned int>> &WormVisitors()
{
	static std::map<unsigned long long, std::set<unsigned int>> tVisitors;
	return tVisitors;
}
void WormLairKill(const IblisQuestEvent *pEvent)
{
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	const int nKills = ++PoisonKills()[((unsigned long long)(unsigned)pEvent->nLevelId << 32) | nSeed];
	const int nPlaced = DarkeningLevelMonsters(pEvent->nLevelId, nSeed, pEvent->nDifficulty);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: Lair of the Worms: %d of %d dead (%s)", nKills, nPlaced, pEvent->szMonster ? pEvent->szMonster : "");
	gpEngine->Log(szLine);
	if (nPlaced < 0 || nKills < nPlaced)
		return;
	/* everyone who has been down in this game has cleared it, whoever's the last kill was (nobody's, too) */
	for (const unsigned int nId : WormVisitors()[((unsigned long long)(unsigned)pEvent->nLevelId << 32) | nSeed]) {
		QuestState tState;
		if (!ReadState(nId, pEvent->nDifficulty, tState) || tState.aCut[CQ_WORMLAIR].nActive == QUEST_DONE)
			continue;
		tState.aCut[CQ_WORMLAIR].nActive = QUEST_DONE;
		if (nId != pEvent->nPlayerId) {   /* his log follows when he is next in town (TownWarps) */
			WriteState(nId, pEvent->nDifficulty, tState);
			gpEngine->Log("quests: Lair of the Worms: done for another player too");
			continue;
		}
		WormState(pEvent, tState, "the cellar clear");
		gpEngine->QuestSound("darkening:questdon");
		SoundLater(CutVoice(pEvent->szPlayerClass, 81), 30);
	}
}
static void ButcherHoard(const IblisQuestEvent *pEvent, unsigned int nPlayerId, const char *szQuest);   /* below */
void WormChest(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aCut[CQ_WORMLAIR].nVar2)
		return;
	tState.aCut[CQ_WORMLAIR].nVar2 = 1;
	if (pEvent->nDifficulty == 2)   /* it wants character level 70: on Hell, and before that a unique of the difficulty's (owner, 2026-12-29) */
		SmithReward(pEvent, "d9f", 85, "Heartsblood Pendant");
	else
		ButcherHoard(pEvent, pEvent->nPlayerId, "Lair of the Worms: the chest's ");
	WormState(pEvent, tState, "the chest");
}

/* The Butcher's Old Chamber (a cut quest, The Darkening 2's; cut_quests.json Q_BUTCHERCHAMBER, its place Belzebub's: docs/CUT_QUESTS.md).
 * With the Butcher's quest done, Wirt tells of it backwards (pegboy21): the quest active, in the log. While it is, a town portal opened
 * in the Butcher's room (within 5 squares of its middle: the room is 8 by 8) opens a red one instead, into the chamber (level 2's exit 4),
 * and once a game the first time in the Butcher's unused video plays. The Butcher dead there (stronger than on level 2: tools/old_butcher.py), the quest is
 * done for everyone who has been there in this game, and each gets what he had kept, once a difficulty (nVar2 1). The way stands for the game; another town portal there is a common one. nVar1 1: told. */
static std::set<unsigned int> &ButcherWays()   /* the games (by seed) whose red portal is open */
{
	static std::set<unsigned int> tWays;
	return tWays;
}
static unsigned int SeedOf(const IblisQuestEvent *pEvent)
{
	return pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
}
static int ButcherChamber()
{
	return gpEngine->LevelIdByName("Darkening - The Butcher's Chamber");
}
bool BoyButcherTalk(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (ButcherChamber() <= 0 || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_BUTCHERCHAMBER];
	if (q.nActive != QUEST_INIT || tState.aQuests[Q_BUTCHER].nActive != QUEST_DONE)
		return false;
	q.nActive = QUEST_ACTIVE;
	q.bLog = 1;
	q.nVar1 = 1;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	CutLine("darkening:pegboy21");
	gpEngine->Log("quests: the Butcher's Chamber: Wirt has told of it");
	return true;
}
enum { HZ_LEVER = 1, HZ_BLACKTONGUE = 2, HZ_GRIMSPIKE = 4 };
struct HorazonGame {   /* what has happened in a game, by its seed */
	bool bTome, bNamed;
	int nDoor;
	std::set<unsigned int> tSeen;
};
static std::map<unsigned int, HorazonGame> &HorazonGames()
{
	static std::map<unsigned int, HorazonGame> tGames;
	return tGames;
}
struct SeaGame {   /* the Sunless Sea's, likewise */
	bool bStones, bWay;
	int nLit;
	std::set<unsigned int> tSeen;
};
static std::map<unsigned int, SeaGame> &SeaGames()
{
	static std::map<unsigned int, SeaGame> tGames;
	return tGames;
}
struct IzualGame {   /* The Fallen Angel's */
	bool bBarrels, bWay;
	int nBroken;
	std::set<unsigned int> tSeen;
};
/* The Strange Map: the players for whom a game's chest has given it */
static std::map<unsigned int, std::set<unsigned int>> &MapGames()
{
	static std::map<unsigned int, std::set<unsigned int>> tGames;
	return tGames;
}
static std::map<unsigned int, IzualGame> &IzualGames()
{
	static std::map<unsigned int, IzualGame> tGames;
	return tGames;
}
struct ShadowGame {   /* Shadowfang's */
	bool bRoom, bWay, bForge, bBurnt;
	int nLit;
	std::set<unsigned int> tSeen;
};
static std::map<unsigned int, ShadowGame> &ShadowGames()
{
	static std::map<unsigned int, ShadowGame> tGames;
	return tGames;
}
/* the player's own line of the cut quests: the Monk has none, and takes the Warrior's, as Diablo II's classes do */
static const char *CutVoice(const char *szClass, int nLine)
{
	return ClassSound(szClass && !strcmp(szClass, "dmk") ? "" : szClass, nLine);
}
/* a game begins: what is counted by a game's seed starts again (a character's next game can have the seed of his last). The first
 * player's unit id comes again only in a new game: a player who joins or rejoins one has a new id */
void TraderNewGame(unsigned int nSeed);   /* trader.h */
static void NewGame(const IblisQuestEvent *pEvent)
{
	static std::map<unsigned int, std::set<unsigned int>> tJoined;
	const unsigned int nSeed = SeedOf(pEvent);
	std::set<unsigned int> &tIds = tJoined[nSeed];
	if (tIds.count(pEvent->nPlayerId)) {
		tIds.clear();
		ButcherWays().erase(nSeed);
		HorazonGames().erase(nSeed);
		SeaGames().erase(nSeed);
		ShadowGames().erase(nSeed);
		IzualGames().erase(nSeed);
		DarkeningLairStage(nSeed, 0);
		MapGames().erase(nSeed);
		TraderNewGame(nSeed);
		DarkeningHavenOpen(nSeed, 0);
		for (auto it = PoisonKills().begin(); it != PoisonKills().end();)
			it = (unsigned int)it->first == nSeed ? PoisonKills().erase(it) : std::next(it);
		for (auto it = WormVisitors().begin(); it != WormVisitors().end();)
			it = (unsigned int)it->first == nSeed ? WormVisitors().erase(it) : std::next(it);
	}
	if (tIds.empty())
		ErrandGame(pEvent);
	tIds.insert(pEvent->nPlayerId);
}
/* what the Butcher has kept: a unique at random (data/darkening/butcher_uniques.txt, tools/old_butcher.py) for a player who hasn't had one of
 * him in this difficulty: of level 1 to 20 on Normal, 21 to 45 on Nightmare, over 45 on Hell */
static void ButcherHoard(const IblisQuestEvent *pEvent, unsigned int nPlayerId, const char *szQuest = "the Butcher's Chamber: he had kept ")
{
	struct Kept { std::string sName, sCode; int nLevel; };
	static std::vector<Kept> tKept;
	if (tKept.empty()) {
		unsigned int nSize = 0;
		const char *pText = (const char *)gpEngine->ReadFile("data\\darkening\\butcher_uniques.txt", &nSize);
		std::string sAll(pText ? pText : "", pText ? nSize : 0);
		for (size_t i = sAll.find('\n'); i != std::string::npos && i + 1 < sAll.size(); i = sAll.find('\n', i + 1)) {
			const std::string sLine = sAll.substr(i + 1, sAll.find_first_of("\r\n", i + 1) - i - 1);
			const size_t a = sLine.find('\t'), b = a == std::string::npos ? a : sLine.find('\t', a + 1);
			if (b != std::string::npos)
				tKept.push_back({ sLine.substr(0, a), sLine.substr(a + 1, b - a - 1), atoi(sLine.c_str() + b + 1) });
		}
	}
	static const int kLevels[3][2] = { { 1, 20 }, { 21, 45 }, { 46, 200 } };
	const int nHow = pEvent->nDifficulty < 0 || pEvent->nDifficulty > 2 ? 0 : pEvent->nDifficulty;
	std::vector<const Kept *> tFit;
	for (const Kept &k : tKept)
		if (k.nLevel >= kLevels[nHow][0] && k.nLevel <= kLevels[nHow][1])
			tFit.push_back(&k);
	if (tFit.empty()) {
		gpEngine->Log("quests: the Butcher's Chamber: no unique to give");
		return;
	}
	static unsigned int nMix = 0x9E3779B9u;
	nMix = nMix * 1664525u + 1013904223u + pEvent->nUnitId + nPlayerId * 7919u + (unsigned int)time(NULL);
	const Kept &tOne = *tFit[(nMix >> 8) % tFit.size()];
	SmithReward(pEvent, tOne.sCode.c_str(), tOne.nLevel, tOne.sName.c_str());
	gpEngine->Log(("quests: " + std::string(szQuest) + tOne.sName).c_str());
}
/* the chamber's events; true when it has dealt with one */
static bool ButcherChamberEvent(const IblisQuestEvent *pEvent)
{
	const int nChamber = ButcherChamber();
	if (nChamber <= 0)
		return false;
	const unsigned int nSeed = SeedOf(pEvent);
	const unsigned long long nKey = ((unsigned long long)(unsigned)nChamber << 32) | nSeed;
	char szLine[160];
	QuestState tState;
	if (pEvent->nEvent == IBLIS_QUEST_PORTAL && pEvent->nPlayerId && DarkeningDungeonLevelOf(pEvent->nLevelId) == 2) {
		int nX, nY;
		if (ButcherWays().count(nSeed) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState)
		    || tState.aCut[CQ_BUTCHERCHAMBER].nActive == QUEST_INIT || !DarkeningExitAt(pEvent->nLevelId, 4, &nX, &nY))
			return true;
		const int nMyX = (pEvent->nX - pEvent->nOriginX) >> 1, nMyY = (pEvent->nY - pEvent->nOriginY) >> 1;
		snprintf(szLine, sizeof(szLine), "quests: the Butcher's Chamber: a town portal at %d,%d, the Butcher's room about %d,%d", nMyX, nMyY, nX, nY);
		gpEngine->Log(szLine);
		if (abs(nMyX - nX) > 4 || abs(nMyY - nY) > 4)
			return true;
		gpEngine->QuestTalkTaken();
		ButcherWays().insert(nSeed);
		gpEngine->ExitSet(pEvent->nLevelId, 4, nChamber);
		gpEngine->ExitSet(nChamber, 0, pEvent->nLevelId);
		return true;
	}
	if (pEvent->nLevelId != nChamber)
		return false;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId) {
		if (WormVisitors()[nKey].insert(pEvent->nPlayerId).second
		    && gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestCinematic) + sizeof(void *)) && gpEngine->QuestCinematic)
			gpEngine->QuestCinematic("butcher-chamber", 0);
		return false;
	}
	if (pEvent->nEvent != IBLIS_QUEST_KILL)
		return false;
	if (!pEvent->szMonster || _stricmp(pEvent->szMonster, "The Butcher (3)"))
		return false;   /* the others there are no part of it */
	for (const unsigned int nId : WormVisitors()[nKey]) {
		if (!ReadState(nId, pEvent->nDifficulty, tState))
			continue;
		Quest &q = tState.aCut[CQ_BUTCHERCHAMBER];
		const bool bWasDone = q.nActive == QUEST_DONE;
		if (!q.nVar2) {
			q.nVar2 = 1;
			ButcherHoard(pEvent, nId);
		} else if (bWasDone) {
			continue;
		}
		q.nActive = QUEST_DONE;
		WriteState(nId, pEvent->nDifficulty, tState);
		if (nId != pEvent->nPlayerId || bWasDone)
			continue;
		SendLog(tState);
		gpEngine->QuestSound("darkening:questdon");
	}
	gpEngine->Log("quests: the Butcher's Chamber done");
	return false;
}

/* Horazon's Sanctum (a cut quest, The Darkening 2's; cut_quests.json Q_HORAZON, its places Belzebub's: docs/CUT_QUESTS.md). Once the
 * player has seen dungeon level 8 Cain tells of it (storyt08). On level 8 an Arcane Tome lies by a marked floor: read, it begins the quest if
 * Cain hasn't, and opens the way to the Sanctum. There Horazon's books are read out by the player (his cut lines: the warning 2, the Golem's 3, the
 * Creature of Flame's 4, the journal 7); the lever opens the way to the Pit, where Blacktongue lies; his death opens the way on to the great
 * hall. There a bound voice speaks (wlock01); the Book of Names calls Grimspike to the circle (5, then 6); the haven's door is shut (100 to
 * 102) until both are dead (57). nVar1: 1 the lever thrown, 2 Blacktongue dead, 4 Grimspike dead, so that the ways open again in a later
 * game; nVar2 1: the haven's chest had */
static void HorazonState(const IblisQuestEvent *pEvent, const QuestState &tState, const char *szWhat)
{
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	const Quest &q = tState.aCut[CQ_HORAZON];
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: Horazon's Sanctum: %s: active %d, var1 %d, var2 %d", szWhat, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
bool StoryHorazonTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (gpEngine->LevelIdByName("Darkening - Horazon's Sanctum") <= 0 || !ReadState(pEvent->nPlayerId, 0, tVisit)
	    || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_HORAZON];
	if (q.nActive != QUEST_INIT || !(tVisit.nVisited & (1u << 8)))
		return false;
	q.nActive = QUEST_ACTIVE;
	q.bLog = 1;
	HorazonState(pEvent, tState, "Cain");
	CutLine("darkening:storyt08");
	return true;
}
/* one of the two dead, for everyone who has been in the Sanctum in this game; the haven opens with the second */
static void HorazonKill(const IblisQuestEvent *pEvent, HorazonGame &tGame, int nBit)
{
	for (const unsigned int nId : tGame.tSeen) {
		QuestState tState;
		if (!ReadState(nId, pEvent->nDifficulty, tState))
			continue;
		Quest &q = tState.aCut[CQ_HORAZON];
		q.nVar1 |= nBit;
		const bool bBoth = (q.nVar1 & (HZ_BLACKTONGUE | HZ_GRIMSPIKE)) == (HZ_BLACKTONGUE | HZ_GRIMSPIKE);
		const bool bEnds = bBoth && q.nActive != QUEST_DONE;
		if (bBoth) {
			q.nActive = QUEST_DONE;
			if (pEvent->nLevelId == gpEngine->LevelIdByName("Darkening - Horazon's Great Hall"))
				DarkeningHavenOpen(SeedOf(pEvent), 1);
		}
		if (nId != pEvent->nPlayerId) {
			WriteState(nId, pEvent->nDifficulty, tState);
			continue;
		}
		HorazonState(pEvent, tState, nBit == HZ_BLACKTONGUE ? "Blacktongue dead" : "Grimspike dead");
		if (bBoth)
			SoundLater(CutVoice(pEvent->szPlayerClass, 57), 30);
		if (bEnds)
			gpEngine->QuestSound("darkening:questdon");
	}
}
/* Lights in the Wood (a cut quest, The Darkening 2's; cut_quests.json Q_ANDARIEL, its places Belzebub's: docs/CUT_QUESTS.md). Once the player
 * has seen dungeon level 11 Gillian tells of the men the lights have drawn (bmaid21): the quest active, in the log, and the crack in the
 * northwest of town open (its exit 7, the square set "woods"), down to the Underground Passage and through it to Forest's Edge. There
 * Andariel dead ends it for everyone who has been in the woods in this game: the player's line 84, and what she had, once a difficulty (nVar2 1): the
 * Pendant of Truth on Hell, which wants character level 70, and one of the uniques of the difficulty before that. Gillian thanks him (bmaid23), nVar1 2 */
static int Woods()
{
	return gpEngine->LevelIdByName("Darkening - Forest's Edge");
}
void WoodsWay(const QuestState &tState)
{
	const int nWoods = Woods(), nTown = gpEngine->LevelIdByName("Darkening - Old Tristram"), nPassage = gpEngine->LevelIdByName("Darkening - Underground Passage");
	if (nWoods <= 0 || nPassage <= 0 || nTown <= 0)
		return;
	const bool bOpen = tState.aCut[CQ_ANDARIEL].nActive != QUEST_INIT;
	if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestSquares) + sizeof(void *)) && gpEngine->QuestSquares)
		gpEngine->QuestSquares(nTown, "woods", bOpen ? 1 : 0);
	if (!bOpen)
		return;
	gpEngine->ExitSet(nTown, 7, nPassage);
	gpEngine->ExitSet(nPassage, 0, nTown);
	gpEngine->ExitSet(nPassage, 1, nWoods);
	gpEngine->ExitSet(nWoods, 0, nPassage);
}
static void WoodsState(const IblisQuestEvent *pEvent, const QuestState &tState, const char *szWhat)
{
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	const Quest &q = tState.aCut[CQ_ANDARIEL];
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: Lights in the Wood: %s: active %d, var1 %d, var2 %d", szWhat, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
bool BarmaidWoodsTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (Woods() <= 0 || !ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_ANDARIEL];
	if (q.nActive == QUEST_INIT && (tVisit.nVisited & (1u << 11))) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 1;
		CutLine("darkening:bmaid21");
	} else if (q.nActive == QUEST_DONE && q.nVar1 != 2) {
		q.nVar1 = 2;
		CutLine("darkening:bmaid23");
	} else
		return false;
	WoodsState(pEvent, tState, "Gillian");
	WoodsWay(tState);
	return true;
}
static bool WoodsEvent(const IblisQuestEvent *pEvent)
{
	const int nWoods = Woods();
	if (nWoods > 0 && pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId && pEvent->nLevelId == gpEngine->LevelIdByName("Darkening - Underground Passage")) {
		QuestState tState;   /* the ways are the town's to open (TownWarps); here too, for whoever comes in otherwise */
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aCut[CQ_ANDARIEL].nActive != QUEST_INIT)
			WoodsWay(tState);
	}
	if (nWoods <= 0 || pEvent->nLevelId != nWoods)
		return false;
	const unsigned long long nKey = ((unsigned long long)(unsigned)nWoods << 32) | SeedOf(pEvent);
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId)
		WormVisitors()[nKey].insert(pEvent->nPlayerId);
	if (pEvent->nEvent != IBLIS_QUEST_KILL || !pEvent->szMonster || _stricmp(pEvent->szMonster, "darkening:Andariel"))
		return false;
	for (const unsigned int nId : WormVisitors()[nKey]) {
		QuestState tState;
		if (!ReadState(nId, pEvent->nDifficulty, tState))
			continue;
		Quest &q = tState.aCut[CQ_ANDARIEL];
		const bool bWasDone = q.nActive == QUEST_DONE;
		if (!q.nVar2) {
			q.nVar2 = 1;
			if (pEvent->nDifficulty == 2)
				SmithReward(pEvent, "d9f", 85, "Pendant of Truth");
			else
				ButcherHoard(pEvent, nId, "Lights in the Wood: she had ");
		} else if (bWasDone)
			continue;
		q.nActive = QUEST_DONE;
		if (nId != pEvent->nPlayerId) {
			WriteState(nId, pEvent->nDifficulty, tState);
			continue;
		}
		WoodsState(pEvent, tState, "Andariel dead");
		if (!bWasDone)
			gpEngine->QuestSound("darkening:questdon");
		SoundLater(CutVoice(pEvent->szPlayerClass, 84), 30);
	}
	return false;
}

/* The Island of the Sunless Sea (a cut quest, The Darkening 2's; cut_quests.json Q_SUNLESSSEA, its places Belzebub's: docs/CUT_QUESTS.md). Once the
 * player has seen dungeon level 11 Farnham tells of it (drunk22). On level 12, in a chamber of its own (drlg_l3.cpp), stand four stones: the
 * three together, "a trinity of rocks", light up when touched, and then the chamber's cave mouth is open; the one apart brings two demons. On the island
 * the player says he has never been there (90); the chest on the great ring ends the quest for him. nVar1 1: the way found, so that it is open
 * in his later games; nVar2 1: the chest had */
static void SeaState(const IblisQuestEvent *pEvent, const QuestState &tState, const char *szWhat)
{
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	const Quest &q = tState.aCut[CQ_SUNLESSSEA];
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: the Sunless Sea: %s: active %d, var1 %d, var2 %d", szWhat, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
static int SunlessSea()
{
	return gpEngine->LevelIdByName("Darkening - Island of the Sunless Sea");
}
bool DrunkSeaTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (SunlessSea() <= 0 || !ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_SUNLESSSEA];
	if (q.nActive != QUEST_INIT || !(tVisit.nVisited & (1u << 11)))
		return false;
	q.nActive = QUEST_ACTIVE;
	q.bLog = 1;
	SeaState(pEvent, tState, "Farnham");
	CutLine("darkening:drunk22");
	return true;
}
static bool SeaEvent(const IblisQuestEvent *pEvent)
{
	const int nSea = SunlessSea(), nLevel = pEvent->nLevelId;
	if (nSea <= 0 || nLevel <= 0 || (nLevel != nSea && DarkeningDungeonLevelOf(nLevel) != 12))
		return false;
	SeaGame &tGame = SeaGames()[SeedOf(pEvent)];
	QuestState tState;
	if (!pEvent->nPlayerId || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_SUNLESSSEA];
	const auto Way = [&](int nFrom) {
		gpEngine->ExitSet(nFrom, 3, nSea);
		gpEngine->ExitSet(nSea, 0, nFrom);
		tGame.bWay = true;
	};
	if (nLevel != nSea) {
		int nX, nY;
		if (pEvent->nEvent == IBLIS_QUEST_ENTER && DarkeningExitAt(nLevel, 3, &nX, &nY)) {
			for (int i = 0; i < 4 && !tGame.bStones; i++)
				gpEngine->QuestObjectAdd("darkening:cairn", nX + kSeaStones[i][0], nY + kSeaStones[i][1]);
			tGame.bStones = true;
			if ((q.nVar1 & 1) && !tGame.bWay)
				Way(nLevel);
			return false;
		}
		if (pEvent->nEvent != IBLIS_QUEST_OBJECT || !pEvent->szObject || !strstr(pEvent->szObject, "cairn"))
			return false;
		const int nMyX = (pEvent->nX - pEvent->nOriginX) >> 1, nMyY = (pEvent->nY - pEvent->nOriginY) >> 1, nStone = DarkeningSeaStone(nLevel, nMyX, nMyY);
		if (nStone == 3 && !(tGame.nLit & 8)) {
			tGame.nLit |= 8;
			gpEngine->QuestSpawnMonster("Storm Rider", nMyX + 1, nMyY + 1);
			gpEngine->QuestSpawnMonster("Storm Rider", nMyX - 1, nMyY + 1);
			gpEngine->Log("quests: the Sunless Sea: the wrong stone");
		}
		if (nStone < 0 || nStone > 2)
			return true;
		tGame.nLit |= 1 << nStone;
		if ((tGame.nLit & 7) != 7 || tGame.bWay)
			return true;
		Way(nLevel);
		q.nVar1 |= 1;
		if (q.nActive == QUEST_INIT) {
			q.nActive = QUEST_ACTIVE;
			q.bLog = 1;
		}
		SeaState(pEvent, tState, "the trinity of rocks");
		return true;
	}
	if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
		if (tGame.tSeen.insert(pEvent->nPlayerId).second && q.nActive != QUEST_DONE)
			SoundLater(CutVoice(pEvent->szPlayerClass, 90), 40);
		return false;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->szObject && strstr(pEvent->szObject, "chest3") && !q.nVar2) {
		q.nVar2 = 1;
		q.nActive = QUEST_DONE;
		SeaState(pEvent, tState, "the island's chest");
		if (pEvent->nDifficulty == 2)   /* it wants character level 61 */
			SmithReward(pEvent, "d9c", 85, "Wellspring");
		else
			ButcherHoard(pEvent, pEvent->nPlayerId, "the Sunless Sea: the chest's ");
		gpEngine->QuestSound("darkening:questdon");
	}
	return false;
}

/* Shadowfang (a cut quest, The Darkening 2's; cut_quests.json Q_SHADOWFANG, its places Belzebub's: docs/CUT_QUESTS.md). Once the player has seen
 * dungeon level 12 Tremain, the priest by the church, tells of the demon Fleshdoom (priest05), who stands on level 13 in every game and drops
 * Shadowfang for a player who still has it to destroy and doesn't carry it. Without it Tremain urges him on (priest06); with it he takes it to end it
 * himself and burns (priest07), and it is left to the player to cast it into the Hellforge. The way there is on level 14: three stones lit, the
 * lever opens a red portal to the River of Flame, and at its far end stands the forge. nVar1 1: Fleshdoom dead, 2: the sword had, 4: Tremain dead, 8: the
 * way open, as it then is in his later games; nVar2 1: the sword destroyed */
static const char kShadowfang[] = "dsf";   /* a base of its own (tools/engine_pack.py), so that no other sword counts for it */
/* Tremain's Charge (a cut quest, The Darkening 2's; cut_quests.json Q_TREMAIN) runs beside Diablo's own Lazarus quest, which stays as it is. Cain sent after
 * Lazarus, Tremain asks for a champion (priest01), urges haste (priest02), and once Lazarus is dead gives Lightforge, his order's mace (priest03); told of the boy
 * on the altar he fears for Albrecht (priest04), and then only prays. If he burns with Shadowfang first, the mace lies by his body (the owner, 2026-12-02).
 * nVar1 1: the mace given, 2: priest04 said */
enum { TC_GIFT = 1, TC_FEARS = 2 };
static bool TremainOn()
{
	static int nOn = -1;
	if (nOn < 0) {
		unsigned int nSize = 0;
		nOn = gpEngine->ReadFile("data\\darkening\\tremain.txt", &nSize) != 0;
	}
	return nOn != 0;
}
/* the townspeople's unused lines about him, one each: among their gossip while he lives */
const char *PriestGossip(const IblisQuestEvent *pEvent, const char *szType)
{
	static const char *const kLines[][2] = { { "TOWN_BMAID", "darkening:bmaid38" }, { "TOWN_SMITH", "darkening:bsmith54" }, { "TOWN_DRUNK", "darkening:drunk33" },
		{ "TOWN_HEALER", "darkening:healer44" }, { "TOWN_PEGBOY", "darkening:pegboy41" }, { "TOWN_STORY", "darkening:storyt32" }, { "TOWN_TAVERN", "darkening:tavown42" },
		{ "TOWN_WITCH", "darkening:witch48" } };
	QuestState tState;
	if (!TremainOn() || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || (tState.aCut[CQ_SHADOWFANG].nVar1 & 4 /* SF_TREMAIN */))
		return 0;
	for (const auto &l : kLines)
		if (!strcmp(l[0], szType))
			return l[1];
	return 0;
}
static void Lightforge(const IblisQuestEvent *pEvent, QuestState &tState, const char *szWhat)
{
	Quest &q = tState.aCut[CQ_TREMAIN];
	q.nActive = QUEST_DONE;
	q.nVar1 |= TC_GIFT;
	if (pEvent->nDifficulty == 0)   /* one that a character of Normal's level can wield (tools/engine_pack.py) */
		SmithReward(pEvent, "e88", 45, "Lightforge (Normal)");
	else
		SmithReward(pEvent, "f88", 85, "Lightforge");
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	gpEngine->Log(szWhat);
}
/* what he has to say of Lazarus; false when nothing, or when it is Fleshdoom's turn */
static bool ChargeTalk(const IblisQuestEvent *pEvent, QuestState &tState)
{
	if (!TremainOn())
		return false;
	Quest &q = tState.aCut[CQ_TREMAIN];
	const Quest &qb = tState.aQuests[Q_BETRAYER], &qs = tState.aCut[CQ_SHADOWFANG];
	if (qb.nActive == QUEST_DONE && !(q.nVar1 & TC_GIFT)) {
		Lightforge(pEvent, tState, "quests: Tremain's Charge: Lazarus dead, Lightforge given");
		CutLine("darkening:priest03");
		return true;
	}
	if (qs.nActive == QUEST_ACTIVE && QuestHasItem(kShadowfang))
		return false;
	if ((q.nVar1 & (TC_GIFT | TC_FEARS)) == TC_GIFT) {
		q.nVar1 |= TC_FEARS;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		CutLine("darkening:priest04");
		return true;
	}
	if (q.nActive == QUEST_INIT && qb.nActive == QUEST_ACTIVE) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		gpEngine->Log("quests: Tremain's Charge: begun");
		CutLine("darkening:priest01");
		return true;
	}
	static std::map<unsigned int, int> tTurns;   /* two things to press for: turn about */
	if (q.nActive != QUEST_ACTIVE || qb.nActive == QUEST_DONE || (qs.nActive == QUEST_ACTIVE && ++tTurns[pEvent->nPlayerId] % 2 == 0))
		return false;
	CutLine("darkening:priest02");
	return true;
}
enum { SF_FLESHDOOM = 1, SF_SWORD = 2, SF_TREMAIN = 4, SF_WAY = 8 };
static int RiverOfFlame()
{
	return gpEngine->LevelIdByName("Darkening - The River of Flame");
}
static void ShadowState(const IblisQuestEvent *pEvent, const QuestState &tState, const char *szWhat)
{
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	const Quest &q = tState.aCut[CQ_SHADOWFANG];
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: Shadowfang: %s: active %d, var1 %d, var2 %d", szWhat, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
/* Tremain's talk */
static void PriestTalk(const IblisQuestEvent *pEvent)
{
	gpEngine->QuestTalkTaken();
	QuestState tVisit, tState;
	if (RiverOfFlame() <= 0 || !ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	if (ChargeTalk(pEvent, tState))
		return;
	Quest &q = tState.aCut[CQ_SHADOWFANG];
	if (q.nActive == QUEST_INIT && (tVisit.nVisited & (1u << 12))) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		ShadowState(pEvent, tState, "Tremain");
		CutLine("darkening:priest05");
	} else if (q.nActive == QUEST_ACTIVE && QuestHasItem(kShadowfang)) {
		q.nVar1 |= SF_FLESHDOOM | SF_SWORD | SF_TREMAIN;
		ShadowState(pEvent, tState, "Tremain burns");
		CutLine("darkening:priest07");
		const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
		gpEngine->QuestMissile("d1_hive_exp", nX, nY);
		ShadowGames()[SeedOf(pEvent)].bBurnt = true;
		if (TremainOn() && !(tState.aCut[CQ_TREMAIN].nVar1 & TC_GIFT))
			Lightforge(pEvent, tState, "quests: Tremain's Charge: he is dead, and Lightforge lies by him");
		gpEngine->QuestMonsterSwap(pEvent->nLevelId, "darkening:town_priest", "darkening:town_priest_burnt");
	} else if (q.nActive == QUEST_ACTIVE && (q.nVar1 & SF_FLESHDOOM)) {
		CutLine("darkening:priest06");
	} else if (q.nActive == QUEST_ACTIVE) {
		CutLine("darkening:priest05");
	} else {
		CutLine("darkening:priest00");
	}
}
static bool ShadowEvent(const IblisQuestEvent *pEvent)
{
	const int nRiver = RiverOfFlame(), nLevel = pEvent->nLevelId;
	if (nRiver <= 0 || !pEvent->nPlayerId)
		return false;
	QuestState tState;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (pEvent->nEvent == IBLIS_QUEST_JOIN || (pEvent->nEvent == IBLIS_QUEST_ENTER && nLevel == nTown)) {   /* he who died at peace doesn't come back */
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && (tState.aCut[CQ_SHADOWFANG].nVar1 & SF_TREMAIN) && !ShadowGames()[SeedOf(pEvent)].bBurnt)
			gpEngine->QuestMonsterRemove(nTown, "darkening:town_priest");
		return false;
	}
	if (pEvent->nEvent == IBLIS_QUEST_TALK && !_stricmp(pEvent->szMonster ? pEvent->szMonster : "", "darkening:town_priest")) {
		PriestTalk(pEvent);
		return true;
	}
	if (pEvent->nEvent == IBLIS_QUEST_PICKUP && pEvent->szItem && !_stricmp(pEvent->szItem, kShadowfang)) {
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			return false;
		Quest &q = tState.aCut[CQ_SHADOWFANG];
		if (q.nActive != QUEST_DONE && !(q.nVar1 & SF_SWORD)) {
			q.nVar1 |= SF_FLESHDOOM | SF_SWORD;
			ShadowState(pEvent, tState, "the sword");
			SoundLater(CutVoice(pEvent->szPlayerClass, 86), 10);
		}
		return false;
	}
	const int nDungeon = DarkeningDungeonLevelOf(nLevel);
	if (nLevel != nRiver && nDungeon != 13 && nDungeon != 14)
		return false;
	ShadowGame &tGame = ShadowGames()[SeedOf(pEvent)];
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && nDungeon == 13)
		tGame.tSeen.insert(pEvent->nPlayerId);
	if (pEvent->nEvent == IBLIS_QUEST_KILL && nDungeon == 13 && pEvent->szMonster && !_stricmp(pEvent->szMonster, "Fleshdoom")) {
		tGame.tSeen.insert(pEvent->nPlayerId);
		for (unsigned int nId : tGame.tSeen) {
			QuestState tOne;
			if (!ReadState(nId, pEvent->nDifficulty, tOne) || tOne.aCut[CQ_SHADOWFANG].nActive == QUEST_DONE)
				continue;
			if (nId == pEvent->nPlayerId && QuestHasItem(kShadowfang))
				continue;
			tOne.aCut[CQ_SHADOWFANG].nVar1 |= SF_FLESHDOOM;
			WriteState(nId, pEvent->nDifficulty, tOne);
			SmithReward(pEvent, kShadowfang, 51, "Shadowfang");
			gpEngine->Log("quests: Shadowfang: Fleshdoom is dead, and the sword lies there");
		}
		return false;
	}
	if (nDungeon != 14 || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_SHADOWFANG];
	const auto Way = [&](int nFrom) {
		gpEngine->ExitSet(nFrom, 3, nRiver);
		gpEngine->ExitSet(nRiver, 0, nFrom);
		tGame.bWay = true;
	};
	if (nLevel == nRiver) {
		if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
			if (!tGame.bForge)
				tGame.bForge = gpEngine->QuestObjectAdd("darkening:hellforge", 147, 29) != 0;
			if (q.nActive == QUEST_ACTIVE && QuestHasItem(kShadowfang))
				SoundLater(CutVoice(pEvent->szPlayerClass, 93), 40);
		}
		if (pEvent->nEvent != IBLIS_QUEST_OBJECT || !pEvent->szObject || !strstr(pEvent->szObject, "hellforge"))
			return false;
		if (q.nActive == QUEST_DONE || !QuestHasItem(kShadowfang))
			return true;
		gpEngine->QuestPlayerItem(kShadowfang, 1);
		q.nActive = QUEST_DONE;
		q.nVar2 = 1;
		ShadowState(pEvent, tState, "the sword is destroyed");
		const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
		static const int kBlasts[4][2] = { { 2, 2 }, { 3, 0 }, { 0, 3 }, { -1, -1 } };   /* before it, so that it doesn't hide them */
		for (const auto &b : kBlasts)
			gpEngine->QuestMissile("d1_hive_exp", nX + b[0], nY + b[1]);
		if (pEvent->nDifficulty > 0)   /* it wants character level 43 */
			SmithReward(pEvent, "e7d", 85, "The Glimmering Blade");
		else
			ButcherHoard(pEvent, pEvent->nPlayerId, "Shadowfang: the Hellforge's ");
		gpEngine->QuestSoundLater("darkening:questdon", 20);
		return true;
	}
	int nX, nY;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && DarkeningExitAt(nLevel, 3, &nX, &nY)) {
		if (!tGame.bRoom) {
			for (const auto &a : kForgeStones)
				gpEngine->QuestObjectAdd("darkening:cairn", nX + a[0], nY + a[1]);
			gpEngine->QuestObjectAdd("darkening:forge_lever", nX + kForgeLever[0], nY + kForgeLever[1]);
			tGame.bRoom = true;
		}
		if ((q.nVar1 & SF_WAY) && !tGame.bWay)
			Way(nLevel);
		return false;
	}
	if (pEvent->nEvent != IBLIS_QUEST_OBJECT || !pEvent->szObject)
		return false;
	if (strstr(pEvent->szObject, "cairn") && DarkeningExitAt(nLevel, 3, &nX, &nY)) {
		const int nMyX = (pEvent->nX - pEvent->nOriginX) >> 1, nMyY = (pEvent->nY - pEvent->nOriginY) >> 1;
		for (int i = 0; i < 3; i++)
			if (abs(nX + kForgeStones[i][0] - nMyX) <= 1 && abs(nY + kForgeStones[i][1] - nMyY) <= 1)
				tGame.nLit |= 1 << i;
		return true;
	}
	if (strstr(pEvent->szObject, "forge_lever")) {
		if (tGame.bWay)
			return true;
		if (tGame.nLit != 7 || !(q.nVar1 & SF_TREMAIN)) {
			gpEngine->QuestSound(CutVoice(pEvent->szPlayerClass, 13));   /* "I can't do that" */
			return true;
		}
		Way(nLevel);
		q.nVar1 |= SF_WAY;
		ShadowState(pEvent, tState, "the lever");
		return true;
	}
	return false;
}

/* The Fallen Angel (a cut quest, The Darkening 2's; cut_quests.json Q_IZUAL, its places Belzebub's: docs/CUT_QUESTS.md). Once the player has seen dungeon
 * level 14 Gillian passes on what Farnham mumbled (bmaid24). On level 15 stand eight barrels in a ring. One broken, Gillian thinks again: the barrel was the
 * key (bmaid25). All broken, a red portal opens in their midst to the Temple of the Damned, where Izual is; he dead, the quest is done for everyone who has
 * been there (line 85), and Gillian closes the tale (bmaid26). nVar1 1: a barrel broken, 2: the way open, as it then is in his later games, 4: bmaid25 said, 8:
 * bmaid26 said; nVar2 1: the blade, or what stands for it, had */
enum { IZ_BARREL = 1, IZ_WAY = 2, IZ_KEY = 4, IZ_TOLD = 8 };
static int TempleOfTheDamned()
{
	return gpEngine->LevelIdByName("Darkening - The Temple of the Damned");
}
static void IzualState(const IblisQuestEvent *pEvent, const QuestState &tState, const char *szWhat)
{
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	const Quest &q = tState.aCut[CQ_IZUAL];
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: The Fallen Angel: %s: active %d, var1 %d, var2 %d", szWhat, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
bool BarmaidIzualTalk(const IblisQuestEvent *pEvent)
{
	QuestState tVisit, tState;
	if (TempleOfTheDamned() <= 0 || !ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_IZUAL];
	if (q.nActive == QUEST_INIT && (tVisit.nVisited & (1u << 14))) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		CutLine("darkening:bmaid24");
	} else if (q.nActive == QUEST_ACTIVE && (q.nVar1 & IZ_BARREL) && !(q.nVar1 & (IZ_WAY | IZ_KEY))) {
		q.nVar1 |= IZ_KEY;
		CutLine("darkening:bmaid25");
	} else if (q.nActive == QUEST_DONE && !(q.nVar1 & IZ_TOLD)) {
		q.nVar1 |= IZ_TOLD;
		CutLine("darkening:bmaid26");
	} else
		return false;
	IzualState(pEvent, tState, "Gillian");
	return true;
}
static bool IzualEvent(const IblisQuestEvent *pEvent)
{
	const int nTemple = TempleOfTheDamned(), nLevel = pEvent->nLevelId;
	if (nTemple <= 0 || nLevel <= 0 || (nLevel != nTemple && nLevel != gpEngine->LevelIdByName("Darkening - Hell 3")))
		return false;
	IzualGame &tGame = IzualGames()[SeedOf(pEvent)];
	QuestState tState;
	if (nLevel == nTemple) {
		if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId)
			tGame.tSeen.insert(pEvent->nPlayerId);
		if (pEvent->nEvent != IBLIS_QUEST_KILL || !pEvent->szMonster || _stricmp(pEvent->szMonster, "darkening:Izual"))
			return false;
		if (pEvent->nPlayerId)
			tGame.tSeen.insert(pEvent->nPlayerId);
		for (const unsigned int nId : tGame.tSeen) {
			if (!ReadState(nId, pEvent->nDifficulty, tState))
				continue;
			Quest &q = tState.aCut[CQ_IZUAL];
			const bool bWasDone = q.nActive == QUEST_DONE;
			if (!q.nVar2) {
				q.nVar2 = 1;
				if (pEvent->nDifficulty == 2)   /* it wants character level 75 */
					SmithReward(pEvent, "f7d", 85, "Heirloom Azurewrath");
				else
					ButcherHoard(pEvent, nId, "The Fallen Angel: he kept ");
			} else if (bWasDone)
				continue;
			q.nActive = QUEST_DONE;
			if (nId != pEvent->nPlayerId) {
				WriteState(nId, pEvent->nDifficulty, tState);
				continue;
			}
			IzualState(pEvent, tState, "Izual is freed");
			if (!bWasDone)
				gpEngine->QuestSound("darkening:questdon");
			SoundLater(CutVoice(pEvent->szPlayerClass, 85), 30);
		}
		return false;
	}
	if (!pEvent->nPlayerId || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_IZUAL];
	const auto Way = [&]() {
		gpEngine->ExitSet(nLevel, 4, nTemple);
		gpEngine->ExitSet(nTemple, 0, nLevel);
		tGame.bWay = true;
	};
	int nX, nY;
	if (!DarkeningExitAt(nLevel, 4, &nX, &nY))
		return false;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
		if ((q.nVar1 & IZ_WAY) && !tGame.bWay)
			Way();
		if (!tGame.bBarrels && !tGame.bWay)
			for (const auto &b : kBarrels)
				gpEngine->QuestObjectAdd("darkening:key_barrel", nX + b[0], nY + b[1]);
		tGame.bBarrels = true;
		return false;
	}
	if (pEvent->nEvent != IBLIS_QUEST_OBJECT || !pEvent->szObject || !strstr(pEvent->szObject, "key_barrel"))
		return false;
	const int nMyX = (pEvent->nX - pEvent->nOriginX) >> 1, nMyY = (pEvent->nY - pEvent->nOriginY) >> 1;
	int nBest = 0, nFar = 1000;   /* the nearest of the eight: Diablo II may lay one a sub-tile off */
	for (int i = 0; i < 8; i++) {
		const int d = abs(nX + kBarrels[i][0] - nMyX) + abs(nY + kBarrels[i][1] - nMyY);
		if (d < nFar)
			nFar = d, nBest = i;
	}
	tGame.nBroken |= 1 << nBest;
	const Quest tWas = q;
	q.nVar1 |= IZ_BARREL;
	if (q.nActive == QUEST_INIT) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
	}
	if (tGame.nBroken == 255 && !tGame.bWay) {
		Way();
		q.nVar1 |= IZ_WAY;
	}
	if (memcmp(&q, &tWas, sizeof(q)))
		IzualState(pEvent, tState, q.nVar1 & IZ_WAY ? "every barrel broken" : "a barrel broken");
	return true;
}

/* The Strange Map (a cut quest, The Darkening 2's; cut_quests.json Q_STRANGEMAP: docs/CUT_QUESTS.md). The great chest at the Unholy Altar holds Diablo's
 * unused Map of the Stars. Cain reads it (storyt22). From Lazarus's death an hour of play runs, counted in minutes (nVar2; Iblis-Engine 0648); the map, used,
 * shows its stars that far on (Diablo's 31 pictures, two minutes each). Once in that time Cain urges the player on (storyt23). The hour gone, the film Diablo
 * never played, Cain's last word on it (storyt24), and Diablo is "The Dark Lord (2)", a quarter stronger (tools/engine_pack.py), until he is dead in that
 * difficulty. nVar1: SM_READ Cain has read it, SM_URGED storyt23 said, SM_FULL the hour gone */
static const char *const kStrangeMap = "dsm";
const int STRANGE_MAP_MINUTES = 60;
static void MapState(const IblisQuestEvent *pEvent, const QuestState &tState, const char *szWhat)
{
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	const Quest &q = tState.aCut[CQ_STRANGEMAP];
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: the Strange Map: %s: active %d, var1 %d, minute %d", szWhat, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
static bool MapRuns(const QuestState &tState)
{
	const Quest &q = tState.aCut[CQ_STRANGEMAP];
	return q.nActive == QUEST_ACTIVE && !(q.nVar1 & SM_FULL) && tState.aQuests[Q_BETRAYER].nActive == QUEST_DONE && tState.aQuests[Q_DIABLO].nActive != QUEST_DONE;
}
bool StoryMapTalk(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!DarkeningStrangeMapOn() || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_STRANGEMAP];
	if (q.nActive != QUEST_ACTIVE)
		return false;
	if (!(q.nVar1 & SM_READ) && QuestHasItem(kStrangeMap)) {
		q.nVar1 |= SM_READ;
		MapState(pEvent, tState, "Cain reads it");
		CutLine((q.nVar1 & SM_FULL) ? "darkening:storyt24" : "darkening:storyt22");
		return true;
	}
	if ((q.nVar1 & SM_READ) && !(q.nVar1 & SM_URGED) && MapRuns(tState)) {
		q.nVar1 |= SM_URGED;
		MapState(pEvent, tState, "Cain urges haste");
		CutLine("darkening:storyt23");
		return true;
	}
	return false;
}
/* Diablo at the height of his power, for the game */
static void DiabloFull()
{
	const int nHell4 = gpEngine->LevelIdByName("Darkening - Hell 4");
	if (nHell4 > 0 && gpEngine->QuestMonsterSwap(nHell4, "The Dark Lord", "The Dark Lord (2)"))
		gpEngine->Log("quests: the Strange Map: Diablo is at his full power");
}
static bool MapEvent(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!DarkeningStrangeMapOn() || !pEvent->nPlayerId)
		return false;
	const bool bItem = pEvent->szItem && !_stricmp(pEvent->szItem, kStrangeMap);
	const bool bChest = pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->szObject && strstr(pEvent->szObject, "chest3")
	    && pEvent->nLevelId == gpEngine->LevelIdByName("Darkening - Lazarus' Lair");
	const bool bEnter = pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nLevelId == gpEngine->LevelIdByName("Darkening - Hell 4");
	if (!bItem && !bChest && !bEnter && pEvent->nEvent != IBLIS_QUEST_MINUTE)
		return false;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_STRANGEMAP];
	if (bEnter) {
		if (q.nActive == QUEST_ACTIVE && (q.nVar1 & SM_FULL))
			DiabloFull();
		return false;
	}
	if (bChest) {
		if (q.nActive != QUEST_INIT || tState.aQuests[Q_DIABLO].nActive == QUEST_DONE || !MapGames()[SeedOf(pEvent)].insert(pEvent->nPlayerId).second)
			return false;
		IblisMonsterDrop tDrop = {};
		tDrop.nSize = sizeof(tDrop);
		tDrop.nDifficulty = pEvent->nDifficulty;
		tDrop.szItem = kStrangeMap;
		tDrop.nItemLevel = 1;
		gpEngine->Log(gpEngine->QuestDrop(&tDrop, (pEvent->nX - pEvent->nOriginX) >> 1, ((pEvent->nY - pEvent->nOriginY) >> 1) + 1)
		    ? "quests: the Strange Map lies by the chest" : "quests: the Strange Map could not be made");
		return false;
	}
	if (pEvent->nEvent == IBLIS_QUEST_PICKUP) {
		if (q.nActive == QUEST_INIT) {
			q.nActive = QUEST_ACTIVE;
			q.bLog = 1;
			MapState(pEvent, tState, "picked up");
		}
		return true;
	}
	if (pEvent->nEvent == IBLIS_QUEST_USE) {
		const int nPicture = q.nVar2 / 2;
		char szKey[16];
		snprintf(szKey, sizeof(szKey), "pictureMap%d", nPicture > 30 ? 30 : nPicture);
		gpEngine->QuestPicture((q.nVar1 & SM_FULL) ? "pictureMapDoom" : szKey);
		return true;
	}
	if (pEvent->nEvent != IBLIS_QUEST_MINUTE)
		return false;   /* dropped: it can be picked up again */
	if (!MapRuns(tState))
		return true;
	if (++q.nVar2 < STRANGE_MAP_MINUTES) {
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		return true;
	}
	q.nVar1 |= SM_FULL;
	MapState(pEvent, tState, "the hour is gone");
	DiabloFull();
	gpEngine->QuestCinematic("doom", 0);
	CutLine("darkening:storyt24");
	return true;
}

static bool HorazonEvent(const IblisQuestEvent *pEvent)
{
	const int nSanctum = gpEngine->LevelIdByName("Darkening - Horazon's Sanctum");
	if (nSanctum <= 0 || pEvent->nLevelId <= 0)
		return false;
	const int nPit = gpEngine->LevelIdByName("Darkening - Horazon's Pit"), nHall = gpEngine->LevelIdByName("Darkening - Horazon's Great Hall");
	const int nLevel = pEvent->nLevelId;
	const bool bEntrance = nLevel != nSanctum && nLevel != nPit && nLevel != nHall && DarkeningDungeonLevelOf(nLevel) == 8;
	if (!bEntrance && nLevel != nSanctum && nLevel != nPit && nLevel != nHall)
		return false;
	const unsigned int nSeed = SeedOf(pEvent);
	HorazonGame &tGame = HorazonGames()[nSeed];
	QuestState tState;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId) {
		int nX, nY;
		if (bEntrance) {
			if (!tGame.bTome && DarkeningExitAt(nLevel, 3, &nX, &nY))
				tGame.bTome = gpEngine->QuestObjectAdd("darkening:bloodbook", nX - 3, nY + 3) != 0;
			return false;
		}
		tGame.tSeen.insert(pEvent->nPlayerId);
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			return false;
		const Quest &q = tState.aCut[CQ_HORAZON];
		if (nLevel == nSanctum && (q.nVar1 & HZ_LEVER)) {
			gpEngine->ExitSet(nSanctum, 1, nPit);
			gpEngine->ExitSet(nPit, 0, nSanctum);
		}
		if (nLevel == nPit && (q.nVar1 & HZ_BLACKTONGUE)) {
			gpEngine->ExitSet(nPit, 1, nHall);
			gpEngine->ExitSet(nHall, 0, nPit);
		}
		if (nLevel == nHall && (q.nVar1 & (HZ_BLACKTONGUE | HZ_GRIMSPIKE)) == (HZ_BLACKTONGUE | HZ_GRIMSPIKE))
			DarkeningHavenOpen(nSeed, 1);
		else if (nLevel == nHall && !tGame.bNamed)
			gpEngine->QuestSoundLater("darkening:wlock01", 60);
		return false;
	}
	if (pEvent->nEvent == IBLIS_QUEST_KILL && pEvent->szMonster) {
		if (!_stricmp(pEvent->szMonster, "Blacktongue (2)")) {
			HorazonKill(pEvent, tGame, HZ_BLACKTONGUE);
			gpEngine->ExitSet(nPit, 1, nHall);
			gpEngine->ExitSet(nHall, 0, nPit);
		} else if (!_stricmp(pEvent->szMonster, "Grimspike (2)")) {
			HorazonKill(pEvent, tGame, HZ_GRIMSPIKE);
		}
		return false;
	}
	if (pEvent->nEvent != IBLIS_QUEST_OBJECT || !pEvent->nPlayerId || !pEvent->szObject || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_HORAZON];
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	if (strstr(pEvent->szObject, "bloodbook")) {
		if (bEntrance) {
			gpEngine->ExitSet(nLevel, 3, nSanctum);
			gpEngine->ExitSet(nSanctum, 0, nLevel);
			if (q.nActive == QUEST_INIT) {
				q.nActive = QUEST_ACTIVE;
				q.bLog = 1;
				HorazonState(pEvent, tState, "the Arcane Tome");
			}
		} else if (nLevel == nSanctum) {   /* as ObjectLabel names them */
			gpEngine->QuestSound(CutVoice(pEvent->szPlayerClass, nY > 70 ? 2 : nX < 30 ? 3 : nX > 60 ? 4 : 7));
		} else if (nLevel == nHall && !tGame.bNamed) {
			tGame.bNamed = true;
			gpEngine->QuestSound(CutVoice(pEvent->szPlayerClass, 5));
			const bool bCame = gpEngine->QuestSpawnMonster("Grimspike (2)", 44, 54) != 0;
			gpEngine->Log(bCame ? "quests: Horazon's Sanctum: Grimspike comes" : "quests: Horazon's Sanctum: Grimspike could not come");
			SoundLater(CutVoice(pEvent->szPlayerClass, 6), 190);
		}
		return true;
	}
	if (nLevel == nSanctum && strstr(pEvent->szObject, "lever")) {
		q.nVar1 |= HZ_LEVER;
		HorazonState(pEvent, tState, "the lever");
		gpEngine->ExitSet(nSanctum, 1, nPit);
		gpEngine->ExitSet(nPit, 0, nSanctum);
		return true;
	}
	if (nLevel == nHall && strstr(pEvent->szObject, "door") && DarkeningHavenDoor(nX, nY) && !DarkeningHavenOpen(nSeed, -1)) {
		gpEngine->QuestSound(CutVoice(pEvent->szPlayerClass, 100 + tGame.nDoor++ % 3));
		return true;
	}
	if (nLevel == nHall && strstr(pEvent->szObject, "chest3") && !q.nVar2 && DarkeningHavenOpen(nSeed, -1)) {
		q.nVar2 = 1;
		HorazonState(pEvent, tState, "the haven's chest");
		if (pEvent->nDifficulty == 2) {   /* the two the quest was given (cut_quests.json) want character level 70 */
			SmithReward(pEvent, "d9f", 85, "The Arcane Torc");
			SmithReward(pEvent, "f80", 85, "Devastator");
		} else {
			ButcherHoard(pEvent, pEvent->nPlayerId, "Horazon's Sanctum: the haven's ");
			ButcherHoard(pEvent, pEvent->nPlayerId, "Horazon's Sanctum: the haven's ");
		}
		return true;
	}
	return !bEntrance;
}

/* inv.cpp InvGetItem's quest items, single player: picking up the Magic Rock or the Anvil of Fury makes its quest active
 * (not yet in the log) and, once Griswold has asked for it, the player says so (PS_WARR87, PS_WARR89) */
void QuestPickup(const IblisQuestEvent *pEvent)
{
	const char *szRock = DarkeningItemCode(IDI_ROCK), *szAnvil = DarkeningItemCode(IDI_ANVIL), *szAmulet = DarkeningItemCode(IDI_OPTAMULET);
	int nQuest, nLine;
	if (!pEvent->szItem)
		return;
	if (TornNotes(pEvent))
		return;
	const char *szMushroom = DarkeningItemCode(IDI_MUSHROOM);
	if (szMushroom && !_stricmp(pEvent->szItem, szMushroom)) {   /* CheckQuestItem: IDI_MUSHROOM at var1 3, line 95, var1 4 */
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			return;
		Quest &q = tState.aQuests[Q_MUSHROOM];
		if (q.nActive == QUEST_ACTIVE && q.nVar1 == 3) {
			SoundLater(ClassSound(pEvent->szPlayerClass, 95), 10);
			q.nVar1 = 4;
			WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
			gpEngine->Log("quests: the Black Mushroom picked up: var1 4");
		}
		return;
	}
	const char *szMap = DarkeningItemCode(IDI_MAPOFDOOM);
	if (szMap && !_stricmp(pEvent->szItem, szMap)) {   /* InvGetItem: IDI_MAPOFDOOM, Grave Matters active, out of the log, PS_WARR79 */
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			return;
		Quest &q = tState.aQuests[Q_GRAVE];
		q.nActive = QUEST_ACTIVE;
		q.nVar1 = 1;
		q.bLog = 0;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		SoundLater(ClassSound(pEvent->szPlayerClass, 79), 10);
		gpEngine->Log("quests: the Cathedral Map picked up: Grave Matters active, var1 1");
		return;
	}
	const char *szElixir = DarkeningItemCode(IDI_GLDNELIX);
	if (szElixir && !_stricmp(pEvent->szItem, szElixir)) {   /* InvGetItem: IDI_GLDNELIX, the player's PS_WARR88 */
		SoundLater(ClassSound(pEvent->szPlayerClass, 88), 30);
		return;
	}
	if (!_stricmp(pEvent->szItem, "f1c")) {   /* InvGetItem: IDI_ARMOFVAL (its base here), Valor done, PS_WARR91 */
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aQuests[Q_BLOOD].nActive == QUEST_DONE
		    || !(tState.aQuests[Q_BLOOD].nVar2 & 0x40))
			return;
		tState.aQuests[Q_BLOOD].nActive = QUEST_DONE;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		SoundLater(ClassSound(pEvent->szPlayerClass, 91), 20);
		gpEngine->Log("quests: Arkaine's Valor picked up: Valor done");
		return;
	}
	if (szAmulet && !_stricmp(pEvent->szItem, szAmulet)) {   /* InvGetItem: IDI_OPTAMULET, the Halls of the Blind done */
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aQuests[Q_BLIND].nActive == QUEST_DONE)
			return;
		tState.aQuests[Q_BLIND].nActive = QUEST_DONE;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		gpEngine->Log("quests: the Optic Amulet picked up: the Halls of the Blind done");
		return;
	}
	if (szRock && !_stricmp(pEvent->szItem, szRock)) {
		nQuest = Q_ROCK;
		nLine = 87;
	} else if (szAnvil && !_stricmp(pEvent->szItem, szAnvil)) {
		nQuest = Q_ANVIL;
		nLine = 89;
	} else
		return;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[nQuest];
	if (q.nActive == QUEST_INIT) {
		q.nActive = QUEST_ACTIVE;
		q.nVar1 = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	}
	if (q.bLog)
		SoundLater(ClassSound(pEvent->szPlayerClass, nLine), 10);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s picked up %s: active %d, log %d", pEvent->szPlayerName, pEvent->szItem, q.nActive, q.bLog);
	gpEngine->Log(szLine);
}

/* a quest's var1 for darkening_native.cpp's objects (Ogden's Sign's chest: var1 2 once Snotspill has spoken; Diablo's
 * InitQuests starts it at 1, here a state's 0 reads as 1), -1 when the player has no state */
extern "C" __declspec(dllexport) int DarkeningQuestVar1(unsigned int nPlayerId, int nDifficulty, int nQuest)
{
	QuestState tState;
	if (nQuest < 0 || nQuest >= 24 || !ReadState(nPlayerId, nDifficulty, tState))
		return -1;
	return nQuest == Q_LTBANNER && tState.aQuests[nQuest].nVar1 == 0 ? 1 : tState.aQuests[nQuest].nVar1;
}

/* a quest's var2 for darkening_native.cpp's objects (the Valor pedestal's stones), -1 when the player has no state */
extern "C" __declspec(dllexport) int DarkeningQuestVar2(unsigned int nPlayerId, int nDifficulty, int nQuest)
{
	QuestState tState;
	if (nQuest < 0 || nQuest >= 24 || !ReadState(nPlayerId, nDifficulty, tState))
		return -1;
	return tState.aQuests[nQuest].nVar2;
}

extern "C" __declspec(dllexport) int DarkeningQuestSetVar2(unsigned int nPlayerId, int nDifficulty, int nQuest, int nVar2)
{
	QuestState tState;
	if (nQuest < 0 || nQuest >= 24 || !ReadState(nPlayerId, nDifficulty, tState))
		return 0;
	tState.aQuests[nQuest].nVar2 = (unsigned char)nVar2;
	WriteState(nPlayerId, nDifficulty, tState);
	return 1;
}

/* The Chamber of Bone, single player: objects.cpp OperateSChambBk, level 6's Mythical Book (OBJ_BOOK2R), makes the quest
 * active and in the log the first time and scrolls the class's TEXT_BONER each read (its way to the chamber opening is
 * darkening_native.cpp's); OperateBook, the chamber's Ancient Tome (OBJ_BOOK2L), ends it: var2 1 tells the object code
 * (after this) to give Guardian once a character, and it sets 2 (Diablo's _qvar2 is unused for this quest). */
void BoneBook(const IblisQuestEvent *pEvent, bool bTome)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_SCHAMB];
	if (bTome) {
		if (q.nActive != QUEST_DONE) {
			q.nActive = QUEST_DONE;
			if (q.nVar2 == 0)
				q.nVar2 = 1;
			gpEngine->QuestSound("darkening:questdon");
		}
	} else {
		if (q.nActive == QUEST_INIT) {
			q.nActive = QUEST_ACTIVE;
			q.bLog = 1;
		}
		TextMessage(ClassBookText(pEvent->szPlayerClass, 235, 243, 239, 259));   /* TEXT_BONER ... */
	}
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s read the %s: the Chamber of Bone active %d, var2 %d, log %d", pEvent->szPlayerName,
	    bTome ? "Ancient Tome" : "Mythical Book", q.nActive, q.nVar2, q.bLog);
	gpEngine->Log(szLine);
}

/* Valor (dungeon level 5), single player: objects.cpp OperateBookLever's Book of Blood and OperatePedistal, inv.cpp's
 * Arkaine's Valor. The book's first read makes the quest active, in the log, var1 1, and leaves the three blood stones
 * (SpawnQuestItem at the piece's 2 * setpc + (19, 26), (31, 26), (25, 33)); each read scrolls the class's TEXT_BLOODY.
 * The pedestal takes a stone from the player each time he uses it carrying one (PlrHasItem, RemoveInvItem), up to three;
 * darkening_native.cpp opens the piece's parts for them, and with the third Arkaine's Valor lies at 2 * setpc + (25, 19)
 * (CreateItem). Picking it up ends the quest (PS_WARR91). Kept per character in var2 (Diablo's _qvar2 is unused here):
 * bits 0 to 2 the stones made, bits 4 and 5 the stones laid, bit 6 the armour made. Difference: as the Optic Amulet,
 * each is made once an event of the player's happens within QuestDrop's reach of its square (the read, a kill, an object
 * used, an item picked up or dropped). */
static bool TryValorItems(const IblisQuestEvent *pEvent, QuestState &tState)
{
	Quest &q = tState.aQuests[Q_BLOOD];
	if (q.nVar1 == 0 || DarkeningDungeonLevelOf(pEvent->nLevelId) != 5)
		return false;
	const bool bArmour = ((q.nVar2 >> 4) & 3) == 3 && !(q.nVar2 & 0x40);
	if ((q.nVar2 & 7) == 7 && !bArmour)
		return false;
	int nSetX = 0, nSetY = 0;
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	if (!DarkeningSetPiece(pEvent->nLevelId, nSeed, pEvent->nDifficulty, &nSetX, &nSetY))
		return false;
	static const int kStone[3][2] = { { 19, 26 }, { 31, 26 }, { 25, 33 } };
	bool bChanged = false;
	char szLine[120];
	for (int k = 0; k < 3; k++) {
		if (q.nVar2 & (1 << k))
			continue;
		IblisMonsterDrop tDrop = {};
		tDrop.nSize = sizeof(tDrop);
		tDrop.nDifficulty = pEvent->nDifficulty;
		tDrop.szItem = DarkeningItemCode(IDI_BLDSTONE);
		tDrop.nItemLevel = 5;
		const int nX = 2 * nSetX + kStone[k][0], nY = 2 * nSetY + kStone[k][1];
		if (!gpEngine->QuestDrop(&tDrop, nX, nY))
			continue;
		q.nVar2 |= 1 << k;
		bChanged = true;
		snprintf(szLine, sizeof(szLine), "quests: a blood stone made at %d,%d", nX, nY);
		gpEngine->Log(szLine);
	}
	if (bArmour) {
		IblisMonsterDrop tDrop = {};
		tDrop.nSize = sizeof(tDrop);
		tDrop.nDifficulty = pEvent->nDifficulty;
		tDrop.szItem = "f1c";   /* the base uniqueitems.txt gives it (its Elite tier) */
		tDrop.nItemLevel = 5;
		tDrop.nQuality = IBLIS_QUALITY_UNIQUE;
		tDrop.szUnique = "Heirloom Arkaine's Valor";
		const int nX = 2 * nSetX + 25, nY = 2 * nSetY + 19;
		if (gpEngine->QuestDrop(&tDrop, nX, nY)) {
			q.nVar2 |= 0x40;
			bChanged = true;
			snprintf(szLine, sizeof(szLine), "quests: Arkaine's Valor made at %d,%d", nX, nY);
			gpEngine->Log(szLine);
		}
	}
	return bChanged;
}
void ValorItemsOwed(const IblisQuestEvent *pEvent)
{
	if (DarkeningDungeonLevelOf(pEvent->nLevelId) != 5)
		return;
	QuestState tState;
	if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && TryValorItems(pEvent, tState))
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
}
void BloodBook(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_BLOOD];
	if (q.nVar1 == 0) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 1;
	}
	TryValorItems(pEvent, tState);
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	TextMessage(ClassBookText(pEvent->szPlayerClass, 236, 244, 240, 260));   /* _oVar7: TEXT_BLOODY ... */
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s read the Book of Blood: active %d, var1 %d, var2 %d", pEvent->szPlayerName, q.nActive, q.nVar1, q.nVar2);
	gpEngine->Log(szLine);
}
void Pedestal(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_BLOOD];
	int nLaid = (q.nVar2 >> 4) & 3;
	const char *szStone = DarkeningItemCode(IDI_BLDSTONE);
	if (nLaid < 3 && QuestHasItem(szStone)) {
		gpEngine->QuestPlayerItem(szStone, 1);   /* RemoveInvItem */
		nLaid++;
		q.nVar2 = (unsigned char)((q.nVar2 & ~0x30) | (nLaid << 4));
	}
	TryValorItems(pEvent, tState);
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s at the pedestal: %d stones laid, var2 %d", pEvent->szPlayerName, nLaid, q.nVar2);
	gpEngine->Log(szLine);
}

/* objects.cpp OperateBookLever's Book of the Blind (dungeon level 7), single player: the first read makes the quest
 * active, in the log, var1 1, and leaves the Optic Amulet in the halls (CreateItem(UITEM_OPTAMULET, x + 5, y + 5), x the
 * piece's 2 * setpc_x + 16); every read scrolls the class's TEXT_BLINDING. The halls' opening is darkening_native.cpp's
 * (the book's object.operate, after this). Kept per character: in a later game the book opens the halls again, without
 * a second amulet (Diablo keeps the level as the player left it).
 * With Iblis-Engine 0342 the read itself makes it (kept until the halls' room fills); with an older engine QuestDrop
 * reaches only the rooms beside the event, so the amulet is made when an event of the player's (the read, a kill, an
 * object used, an item picked up or dropped) happens near the halls:
 * var2 1 while it is owed, 2 once made (Diablo's _qvar2 is unused for this quest). */
static bool TryBlindAmulet(const IblisQuestEvent *pEvent, QuestState &tState)
{
	Quest &q = tState.aQuests[Q_BLIND];
	if (q.nVar2 != 1 || DarkeningDungeonLevelOf(pEvent->nLevelId) != 7)
		return false;
	int nSetX = 0, nSetY = 0;
	const unsigned int nSeed = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0;
	if (!DarkeningSetPiece(pEvent->nLevelId, nSeed, pEvent->nDifficulty, &nSetX, &nSetY))
		return false;
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = DarkeningItemCode(IDI_OPTAMULET);
	tDrop.nItemLevel = 7;
	tDrop.nQuality = IBLIS_QUALITY_UNIQUE;
	tDrop.szUnique = "Optic Amulet";
	const int nX = 2 * nSetX + 21, nY = 2 * nSetY + 21;
	if (!gpEngine->QuestDrop(&tDrop, nX, nY))
		return false;
	q.nVar2 = 2;
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: the Optic Amulet made at the halls' square %d,%d", nX, nY);
	gpEngine->Log(szLine);
	return true;
}
void BlindAmuletOwed(const IblisQuestEvent *pEvent)
{
	if (DarkeningDungeonLevelOf(pEvent->nLevelId) != 7)
		return;
	QuestState tState;
	if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && TryBlindAmulet(pEvent, tState))
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
}
void BlindBook(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_BLIND];
	if (q.nVar1 == 0) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 1;
		q.nVar2 = 1;   /* the amulet owed */
	}
	TryBlindAmulet(pEvent, tState);
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	TextMessage(ClassBookText(pEvent->szPlayerClass, 237, 245, 241, 261));   /* _oVar7: TEXT_BLINDING ... */
	char szLine[200];
	snprintf(szLine, sizeof(szLine), "quests: %s read the Book of the Blind: active %d, var1 %d, amulet %d, log %d", pEvent->szPlayerName, q.nActive,
	    q.nVar1, q.nVar2, q.bLog);
	gpEngine->Log(szLine);
}

/* TalkToTowner: the greeting and the store */
bool StoreTalk(const IblisQuestEvent *pEvent)
{
	for (int i = 0; i < (int)(sizeof(kStores) / sizeof(kStores[0])); i++) {
		if (!IsMonster(pEvent->szMonster, kStores[i].szTowner))
			continue;
		gpEngine->QuestTalkTaken();
		if (TownerQuestTalk(pEvent, kStores[i]) || ErrandAsked(pEvent, kStores[i]))
			return true;
		if (!HasStoreBox())
			return true;
		Talk &t = TalkOf(pEvent->nPlayerId);
		t.nStore = i;
		t.nNpcId = pEvent->nUnitId;
		t.nCowClicks = 0;   /* TownerTalk: sgdwCowClicks, sgnCowMsg */
		t.nCowMsg = 0;
		TextMessage(kStores[i].nGreet);   /* TownerTalk */
		if (kStores[i].nMenu == MENU_HEALER)
			HealerHeals();
		gpStoreEvent = pEvent;
		ShowStore(i, -1);
		return true;
	}
	return false;
}

/* the townsperson's menu again with a row chosen (the stores' lists going back, STextESC) */
int gnBackStore = -1;
void BackToStore(int nSelected)
{
	if (gnBackStore >= 0)
		ShowStore(gnBackStore, nSelected);
}

/* STextEnter, STextESC */
void StoreMenu(const IblisQuestEvent *pEvent)
{
	Talk &t = TalkOf(pEvent->nPlayerId);
	if (t.nStore < 0 || !HasStoreBox())
		return;
	const Store &st = kStores[t.nStore];
	const int nMenu = (int)pEvent->nUnitId, nRow = pEvent->nExit;
	gpStoreEvent = pEvent;
	if (nMenu == st.nMenu) {
		if (nRow == TalkRow(t.nStore)) {   /* S_SmithEnter's "Talk to Griswold": talker, stextshold, gossipstart ... */
			QuestState tState;
			if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
				memset(&tState, 0, sizeof(tState));
			ShowTalk(t, tState);
			return;
		}
		if (TradeKey(t.nStore) && nRow == kTradeRow) {
			gpEngine->QuestMenuClose();
			const int nTowner = st.nMenu;
			t.nStore = -1;
			StoresTrade(pEvent, nTowner, t.nNpcId);
			return;
		}
		gnBackStore = t.nStore;
		if (StoresMenu(pEvent, st.nMenu, nMenu, nRow, &BackToStore))   /* the stores' lists (darkening_stores.cpp) */
			return;
		/* the goodbye row, Esc, and the stores not built yet */
		gpEngine->QuestMenuClose();
		t.nStore = -1;
		return;
	}
	if (nMenu == MENU_ERRAND) {
		ErrandMenu(pEvent);
		return;
	}
	gnBackStore = t.nStore;
	if (StoresMenu(pEvent, 0, nMenu, nRow, &BackToStore))
		return;
	if (nMenu == MENU_GOSSIP + t.nStore) {
		if (nRow < 0 || nRow == 22) {   /* "Back", Esc: the store again, its talk row chosen (stextlhold) */
			ShowStore(t.nStore, TalkRow(t.nStore));
			return;
		}
		/* the menu stays under the text, the row chosen, and is there again when the text ends, as Diablo's store
		 * (stextflag) stays under its quest box (qtextflag). Its rows are sent again: the store box shows only the rows
		 * sent before a show, and a show alone left it empty (owner, 2026-12-15: "when finishing a dialogue with an npc
		 * a blank window is left over instead of the dialogue option screen again") */
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			memset(&tState, 0, sizeof(tState));
		if (nRow == t.nGossipRow) {   /* S_TalkEnter's gossip: the same one while the seed holds */
			const char *szPriest = PriestGossip(pEvent, st.szType);
			const int nText = SeededRandom(t.aSeed[t.nStore], st.nGossipTo - st.nGossipFrom + (szPriest ? 2 : 1));
			if (nText > st.nGossipTo - st.nGossipFrom)
				CutLine(szPriest);
			else
				TextMessage(st.nGossipFrom + nText);
			ShowTalk(t, tState, nRow);
			return;
		}
		if (nRow > 0 && nRow < 24 && t.aQuestRow[nRow] == ERRAND_TOPIC) {
			ShowErrand(t, tState);
			return;
		}
		if (nRow > 0 && nRow < 24 && t.aQuestRow[nRow] >= 0) {
			TextMessage(t.aQuestRow[nRow]);
			ShowTalk(t, tState, nRow);
			return;
		}
	}
}

extern "C" void DarkeningNoteOrigin(int nLevelId, int nOriginX, int nOriginY);   /* darkening_native.cpp: for Warp */
/* objects.cpp OperateBookLever's Steel Tome (dungeon level 13), single player: the first read makes the Warlord's quest
 * active, in the log, var1 1; every read scrolls the class's TEXT_BLOODWAR. The hall's opening is darkening_native.cpp's.
 * The Warlord waits in it to talk (MonsterTalk: TEXT_WARLRD9, var1 2, then he fights). */
void SteelTome(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_WARLORD];
	if (q.nVar1 == 0) {
		q.nActive = QUEST_ACTIVE;
		q.bLog = 1;
		q.nVar1 = 1;
	}
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	TextMessage(ClassBookText(pEvent->szPlayerClass, 238, 246, 242, 262));   /* _oVar7: TEXT_BLOODWAR ... */
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s read the Steel Tome: active %d, var1 %d", pEvent->szPlayerName, q.nActive, q.nVar1);
	gpEngine->Log(szLine);
}

/* CreatePlrItems and SetPlrHandItem (Hellfire): the Sorcerer starts with her Short Staff of Mana holding 18 charges
 * of Mana (Diablo 1.09: 40 of Charged Bolt, on another staff). Diablo II's starting items come from charstats.txt
 * with no charged skill, so on joining a game a Sorcerer's Short Staff of Mana that has never had one is given them,
 * at level 1 as the drop's staves (Iblis-Engine 0358 keeps them in the save). One spent to 0 keeps its charged skill
 * and gets nothing more. */
static void StartingStaffCharges(const IblisQuestEvent *pEvent)
{
	if (pEvent->nSize < (int)(offsetof(IblisQuestEvent, nPlayerLevel) + sizeof(int)) || !pEvent->szPlayerClass
	    || strcmp(pEvent->szPlayerClass, "dsr") != 0)
		return;
	const int nMana = gpEngine->SkillIdByName("darkening:Mana");
	if (nMana < 0)
		return;
	IblisUserItem aItems[128];
	int nItems = gpEngine->UserItems(aItems, 128);
	if (nItems > 128)
		nItems = 128;
	for (int i = 0; i < nItems; i++) {
		if (strcmp(aItems[i].szCode, "d05") && strcmp(aItems[i].szCode, "e05") && strcmp(aItems[i].szCode, "f05"))
			continue;
		IblisUserItemInfo tInfo;
		memset(&tInfo, 0, sizeof(tInfo));
		tInfo.nSize = sizeof(tInfo);
		if (!gpEngine->UserItemInfo(aItems[i].nItemId, &tInfo) || tInfo.nChargedSkill >= 0)
			continue;
		if (gpEngine->UserTargetItem(aItems[i].nItemId) && gpEngine->SkillSetItemStat(204, (nMana << 6) | 1, 18 | (18 << 8))) {
			char szLine[128];
			snprintf(szLine, sizeof(szLine), "%s: the Short Staff of Mana given its 18 charges of Mana", pEvent->szPlayerName);
			gpEngine->Log(szLine);
		}
	}
}

/* Lazarus's lair (objects.cpp OperateBook and Obj_Circle, monster.cpp MAI_Lazurus, single player). Each of its two books of Vileness, read, opens its half
 * and takes the reader to the cell above it (27,29 or 43,29). Both read, the circle at 35,36 opens the altar room and takes him before the altar (35,46), var1 4.
 * There Lazarus's film plays, he speaks (TEXT_VILE13), the south opens and he and his two fight, var1 6. Differences: a book counts from wherever it can be read,
 * not only from the circle before it; he fights as his speech starts, as the Warlord does, not once it is over. */
static void LairOpens(const IblisQuestEvent *pEvent, int nStage)
{
	static int aSquares[4096][4];
	const int n = DarkeningQuestMapChange(pEvent->nLevelId, pEvent->nGameSeed, pEvent->nDifficulty, Q_BETRAYER, nStage, aSquares, 4096);
	for (int i = 0; i < n; i++)
		gpEngine->QuestLevelSquare(pEvent->nLevelId, aSquares[i][0], aSquares[i][1], aSquares[i][2], aSquares[i][3]);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: Lazarus's lair: open to %d, %d squares", DarkeningLairStage(pEvent->nGameSeed, -1), n);
	gpEngine->Log(szLine);
}
static bool LairEvent(const IblisQuestEvent *pEvent)
{
	if (!pEvent->nPlayerId || pEvent->nLevelId <= 0 || pEvent->nLevelId != gpEngine->LevelIdByName("Darkening - Lazarus' Lair")
	    || pEvent->nSize < (int)(offsetof(IblisQuestEvent, nTargetY) + sizeof(int)))
		return false;
	const bool bWatch = gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestWatch) + sizeof(void *)) && gpEngine->QuestWatch;   /* Iblis-Engine 0649 */
	const int nStage = DarkeningLairStage(pEvent->nGameSeed, -1);
	const bool bBook = pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->szObject && strstr(pEvent->szObject, "book2l");
	if (bBook) {
		const bool bWest = ((pEvent->nX - pEvent->nOriginX) >> 1) < 36;
		if (nStage & (bWest ? 1 : 2))
			return true;
		if (bWatch)
			gpEngine->QuestWatch(pEvent->nLevelId, 35, 36, 1);
		LairOpens(pEvent, bWest ? 1 : 2);
		gpEngine->UserTeleport(bWest ? 27 : 43, 29);
		if (bWatch || (nStage | (bWest ? 1 : 2)) != 3)
			return true;
	} else if (pEvent->nEvent != IBLIS_QUEST_STEP || (nStage & 7) != 3)
		return false;
	LairOpens(pEvent, 4);
	gpEngine->UserTeleport(35, 46);
	gpEngine->QuestCinematic("lazarus", 0);   /* PlayInGameMovie("gendata\\fprst3.smk") */
	LairOpens(pEvent, 8);
	TextMessage(35);   /* TEXT_VILE13 */
	QuestState tState;
	if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aQuests[Q_BETRAYER].nActive == QUEST_ACTIVE) {
		tState.aQuests[Q_BETRAYER].nVar1 = 6;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	}
	return true;
}

#include "trader.h"

void QuestEvent(const IblisQuestEvent *pEvent)
{
	gszLogClass = pEvent->nSize >= (int)(offsetof(IblisQuestEvent, szPlayerClass) + sizeof(void *)) && pEvent->szPlayerClass ? pEvent->szPlayerClass : "";
	if (pEvent->nLevelId > 0)
		DarkeningNoteOrigin(pEvent->nLevelId, pEvent->nOriginX, pEvent->nOriginY);
	if (pEvent->nSize < (int)(offsetof(IblisQuestEvent, nPlayerLevel) + sizeof(int)))
		return;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nLevelId > 0 && gpEngine->LevelIdByName("Darkening - King Leoric's Tomb") == pEvent->nLevelId)
		LeoricEvent(pEvent);
	if (pEvent->nEvent == IBLIS_QUEST_KILL && IsMonster(pEvent->szMonster, "Skeleton King"))
		LeoricEvent(pEvent);
	if ((pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId || pEvent->nEvent == IBLIS_QUEST_KILL) && IsPoisonWater(pEvent->nLevelId))
		PoisonWaterEvent(pEvent);
	if (pEvent->nEvent == IBLIS_QUEST_JOIN && pEvent->nPlayerId)
		NewGame(pEvent);
	if ((pEvent->nEvent == IBLIS_QUEST_KILL || pEvent->nEvent == IBLIS_QUEST_ENTER || pEvent->nEvent == IBLIS_QUEST_OBJECT || pEvent->nEvent == IBLIS_QUEST_PICKUP) && pEvent->nPlayerId)
		ErrandEvent(pEvent);
	if (TraderEvent(pEvent))
		return;
	if (ButcherChamberEvent(pEvent) || HorazonEvent(pEvent) || WoodsEvent(pEvent) || SeaEvent(pEvent) || ShadowEvent(pEvent) || IzualEvent(pEvent) || LairEvent(pEvent) || MapEvent(pEvent))
		return;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId && IsWormLair(pEvent->nLevelId))
		WormVisitors()[((unsigned long long)(unsigned)pEvent->nLevelId << 32) | (pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(int)) ? pEvent->nGameSeed : 0)].insert(pEvent->nPlayerId);
	if (pEvent->nEvent == IBLIS_QUEST_KILL && IsWormLair(pEvent->nLevelId))
		WormLairKill(pEvent);
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "chest3") && IsWormLair(pEvent->nLevelId)) {
		WormChest(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId) {
		QuestState tVisit;
		const int nDungeon = DarkeningDungeonLevelOf(pEvent->nLevelId);
		if (ReadState(pEvent->nPlayerId, 0, tVisit)) {
			gbLevelSeenBefore = nDungeon > 0 && (tVisit.nVisited & (1u << nDungeon));
			if (nDungeon > 0 && !(tVisit.nVisited & (1u << nDungeon))) {   /* _pLvlVisited, the character's */
				const unsigned int nBefore = tVisit.nVisited;
				tVisit.nVisited |= 1u << nDungeon;
				WriteState(pEvent->nPlayerId, 0, tVisit);
				DungeonMessage(pEvent, nDungeon, nBefore);   /* PlayDungMsgs */
				DefilerEnter(pEvent, nDungeon);
			}
			if (pEvent->nLevelId == gpEngine->LevelIdByName("Darkening - Old Tristram")) {
				QuestState tPeople;
				if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tPeople))
					TownPeople(tPeople);
				TalkSeeds(pEvent->nPlayerId);
				int nDeepest = 0;   /* SetupTownStores, single player: the last level visited, counting down from the deepest */
				for (int i = 1; i < 25; i++)
					if (tVisit.nVisited & (1u << i))
						nDeepest = i;
				StoresSetupTown(pEvent, nDeepest);
			}
		}
		TownWarps(pEvent);
		ElixirOwed(pEvent);
		TomeOwed(pEvent);
		CornerstoneEnter(pEvent);   /* CornerstoneLoad */
		if (DarkeningDungeonLevelOf(pEvent->nLevelId) == 24) {
			QuestState tNakrul;   /* SyncNakrulRoom */
			if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tNakrul) && tNakrul.aQuests[Q_NAKRUL].nActive == QUEST_DONE)
				NakrulRoom(pEvent);
		}
		{
			const int nBookLevel = DarkeningDungeonLevelOf(pEvent->nLevelId);
			QuestState tBooks;
			if ((nBookLevel == 7 || nBookLevel == 13 || nBookLevel == 6) && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tBooks)) {
				if (nBookLevel == 7 && tBooks.aQuests[Q_BLIND].nVar1 != 0)
					BookMap(pEvent, Q_BLIND);
				if (nBookLevel == 13 && tBooks.aQuests[Q_WARLORD].nVar1 != 0)
					BookMap(pEvent, Q_WARLORD);
				if (nBookLevel == 6 && tBooks.aQuests[Q_SCHAMB].nActive != QUEST_INIT)
					BookMap(pEvent, Q_SCHAMB);
			}
		}
		if (DarkeningDungeonLevelOf(pEvent->nLevelId) == 4 && pEvent->nLevelId == gpEngine->LevelIdByName("Darkening - Cathedral 4")) {
			QuestState tBanner;   /* ResyncQuests: Ogden's Sign's pieces as far as its var1 */
			if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tBanner))
				BannerMap(pEvent, tBanner.aQuests[Q_LTBANNER].nVar1);
		}
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_DROP && pEvent->nPlayerId && (FarmerDrop(pEvent) || GraveDrop(pEvent) || CornerstoneDrop(pEvent)))
		return;
	if (pEvent->nEvent == IBLIS_QUEST_KILL && IsMonster(pEvent->szMonster, "The Defiler"))
		DefilerKill(pEvent);
	const bool bValorObject = pEvent->szObject && (strstr(pEvent->szObject, "bloodbook") || strstr(pEvent->szObject, "pedistal"));
	if ((pEvent->nEvent == IBLIS_QUEST_KILL || pEvent->nEvent == IBLIS_QUEST_PICKUP || pEvent->nEvent == IBLIS_QUEST_DROP
	        || (pEvent->nEvent == IBLIS_QUEST_OBJECT && !(pEvent->szObject && strstr(pEvent->szObject, "blindbook")) && !bValorObject))
	    && pEvent->nPlayerId) {
		BlindAmuletOwed(pEvent);   /* the Optic Amulet, once its square is in reach */
		ValorItemsOwed(pEvent);    /* the blood stones and Arkaine's Valor */
		ElixirOwed(pEvent);        /* the Golden Elixir */
		TomeOwed(pEvent);          /* the Fungal Tome */
	}
	if (pEvent->nEvent == IBLIS_QUEST_KILL && IsMonster(pEvent->szMonster, "Na-Krul"))
		NakrulKill(pEvent);
	if (pEvent->nEvent == IBLIS_QUEST_USE && pEvent->nPlayerId && pEvent->szItem) {   /* UseInvItem's lines */
		const char *szTome = DarkeningItemCode(IDI_FUNGALTM), *szMushroom = DarkeningItemCode(IDI_MUSHROOM);
		if (szTome && !_stricmp(pEvent->szItem, szTome)) {
			gpEngine->QuestSound("darkening:invbook");   /* IS_IBOOK */
			SoundLater(ClassSound(pEvent->szPlayerClass, 29), 10);
			return;
		}
		if (szMushroom && !_stricmp(pEvent->szItem, szMushroom)) {
			SoundLater(ClassSound(pEvent->szPlayerClass, 95), 10);
			return;
		}
		const char *szNote = DarkeningItemCode(IDI_FULLNOTE);
		if (szNote && !_stricmp(pEvent->szItem, szNote)) {   /* IMISC_NOTE: text 322 */
			TextMessage(322);
			return;
		}
		const char *szMap = DarkeningItemCode(IDI_MAPOFDOOM);
		if (szMap && !_stricmp(pEvent->szItem, szMap)) {   /* IMISC_MAPOFDOOM: doom_init, MapZtown.CEL until a click or key */
			const bool bShown = gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestPicture) + sizeof(void *)) && gpEngine->QuestPicture
			    && gpEngine->QuestPicture("pictureDoom");
			gpEngine->Log(bShown ? "quests: the Cathedral Map shown" : "quests: the Cathedral Map: no picture (Iblis-Engine 0347 or its art)");
			return;
		}
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "book2r")
	    && DarkeningDungeonLevelOf(pEvent->nLevelId) == 6) {
		BoneBook(pEvent, false);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "book2l")
	    && DarkeningDungeonLevelOf(pEvent->nLevelId) == 6) {
		BoneBook(pEvent, true);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "storybook")) {
		StoryBook(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "lever"))
		NakrulLever(pEvent);   /* level 24's (the lever's own use is darkening_native.cpp's) */
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "mushpatch")) {
		MushPatch(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "signchest")) {
		/* OperateInnSignChest before var1 2: the player's line 24 ("I can't open this... yet"); the chest is native's */
		if (DarkeningQuestVar1(pEvent->nPlayerId, pEvent->nDifficulty, Q_LTBANNER) != 2)
			gpEngine->QuestSound(ClassSound(pEvent->szPlayerClass, 24));
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "bloodbook")) {
		BloodBook(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "pedistal")) {
		Pedestal(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "blindbook")) {
		BlindBook(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT && pEvent->nPlayerId && pEvent->szObject && strstr(pEvent->szObject, "steeltome")) {
		SteelTome(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_PICKUP && pEvent->nPlayerId) {
		CornerstonePickup(pEvent);
		QuestPickup(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_MENU && pEvent->nPlayerId) {
		StoreMenu(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_TALK && pEvent->nPlayerId && IsTalkingRow(pEvent->szMonster)) {
		MonsterTalk(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_KILL && pEvent->nPlayerId && IsMonster(pEvent->szMonster, "Gharbad the Weak")) {
		QuestState tState;   /* CheckQuestKill: Gharbad done, the player's PS_WARR61 */
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aQuests[Q_GARBUD].nActive != QUEST_DONE) {
			tState.aQuests[Q_GARBUD].nActive = QUEST_DONE;
			WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
			SendLog(tState);
			SoundLater(ClassSound(pEvent->szPlayerClass, 61), 30);
			gpEngine->Log("quests: Gharbad the Weak dead: his quest done");
		}
	}
	/* CheckQuestKill: Zhar done with the player's PS_WARR62, the Warlord with PS_WARR94 */
	const int nKilledQuest = pEvent->nEvent != IBLIS_QUEST_KILL || !pEvent->nPlayerId ? -1
	    : IsMonster(pEvent->szMonster, "Zhar the Mad") ? Q_ZHAR : IsMonster(pEvent->szMonster, "Warlord of Blood") ? Q_WARLORD : -1;
	if (nKilledQuest >= 0) {
		QuestState tState;
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aQuests[nKilledQuest].nActive != QUEST_DONE) {
			tState.aQuests[nKilledQuest].nActive = QUEST_DONE;
			WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
			SendLog(tState);
			SoundLater(ClassSound(pEvent->szPlayerClass, nKilledQuest == Q_ZHAR ? 62 : 94), 30);
			gpEngine->Log(nKilledQuest == Q_ZHAR ? "quests: Zhar the Mad dead: his quest done" : "quests: the Warlord of Blood dead: his quest done");
		}
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_TALK && pEvent->nPlayerId && IsMonster(pEvent->szMonster, "darkening:town_farmer")) {
		FarmerTalk(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_TRADE && pEvent->nPlayerId) {
		StoresSold(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_TALK && pEvent->nPlayerId && StoreTalk(pEvent))
		return;
	if (pEvent->nEvent == IBLIS_QUEST_TALK && pEvent->nPlayerId && !strncmp(pEvent->szMonster, "darkening:town_cow", 18)) {
		gpEngine->QuestTalkTaken();
		CowSFX(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_JOIN && pEvent->nPlayerId) {
		StartingStaffCharges(pEvent);
		QuestState tJoined;
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tJoined)) {
			SendLog(tJoined);
			TownDead(tJoined);
			TownPeople(tJoined);
		}
		return;
	}
	const bool bTalk = pEvent->nEvent == IBLIS_QUEST_TALK && pEvent->nPlayerId && (IsMonster(pEvent->szMonster, "darkening:town_deadguy")
	    || IsMonster(pEvent->szMonster, "darkening:town_deadguy_slain"));
	if (pEvent->nEvent == IBLIS_QUEST_KILL && pEvent->nPlayerId && IsMonster(pEvent->szMonster, "The Dark Lord")) {
		/* monster.cpp M_DiabloDeath and DoEnding, single player: Diablo's quest done (and so Diablo killed in this
		 * difficulty, pDiabloKillLevel), then the class's victory movie, Diabend, and the menu (Iblis-Engine 0169) */
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			return;
		tState.aQuests[Q_DIABLO].nActive = QUEST_DONE;
		if (tState.aCut[CQ_STRANGEMAP].nActive == QUEST_ACTIVE) {
			tState.aCut[CQ_STRANGEMAP].nActive = QUEST_DONE;
			gpEngine->Log("quests: the Strange Map: Diablo is dead");
		}
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		const char *szClass = pEvent->szPlayerClass;
		const char *szEnding = "diablo-warrior";   /* DiabVic2; a Diablo II class as the Warrior */
		if (szClass && (strstr(szClass, "rog") || strstr(szClass, "Rog")))
			szEnding = "diablo-rogue";   /* DiabVic3 */
		else if (szClass && (strstr(szClass, "sor") || strstr(szClass, "Sor") || strstr(szClass, "mon") || strstr(szClass, "Mon")))
			szEnding = "diablo-sorcerer";   /* DiabVic1, the Monk's too */
		char szLine[160];
		snprintf(szLine, sizeof(szLine), "quests: %s killed Diablo: Diablo done; the ending %s", pEvent->szPlayerName, szEnding);
		gpEngine->Log(szLine);
		/* M_DiabloDeath: every other monster of the level dies; M_DoDeath: the view goes to Diablo one square a tick
		 * while his death plays; PrepDoEnding at its 140th tick: the movies (Iblis-Engine 0174). An older engine plays
		 * the movies at once. */
		/* M_DiabloDeath's AddLight(mx, my, 8): a light at his body through the ending (tools/missile_pack.py) */
		if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestMissile) + sizeof(void *)) && gpEngine->QuestMissile)
			gpEngine->Log(gpEngine->QuestMissile("d1_diablo_light", (pEvent->nX - pEvent->nOriginX) / 2, (pEvent->nY - pEvent->nOriginY) / 2)
			    ? "quests: Diablo's light at his body" : "quests: Diablo's light not made");
		if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestEnding) + sizeof(void *)) && gpEngine->QuestEnding
		    && gpEngine->QuestEnding((pEvent->nX - pEvent->nOriginX) / 2, (pEvent->nY - pEvent->nOriginY) / 2, 140, szEnding))
			return;
		if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestCinematic) + sizeof(void *)) && gpEngine->QuestCinematic)
			gpEngine->QuestCinematic(szEnding, 1);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_KILL && pEvent->nPlayerId && IsMonster(pEvent->szMonster, "Arch-Bishop Lazarus")) {
		/* quests.cpp CheckQuestKill, single player: the quest done, var1 7 (its var2, the lair's state, isn't kept), Diablo's quest active, the
		 * player's line 83 */
		QuestState tState;
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			return;
		Quest &qb = tState.aQuests[Q_BETRAYER];
		qb.nActive = QUEST_DONE;
		qb.nVar1 = 7;
		tState.aQuests[Q_DIABLO].nActive = QUEST_ACTIVE;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		OpenPentagram(pEvent, tState);
		SoundLater(ClassSound(pEvent->szPlayerClass, 83), 30);   /* PS_WARR83 */
		char szLine[160];
		snprintf(szLine, sizeof(szLine), "quests: %s killed Lazarus: Archbishop Lazarus done, var1 7; Diablo active", pEvent->szPlayerName);
		gpEngine->Log(szLine);
		return;
	}
	const bool bKill = pEvent->nEvent == IBLIS_QUEST_KILL && IsMonster(pEvent->szMonster, "The Butcher");
	if (!bTalk && !bKill) {
		/* the other townsfolk: Diablo's own talk and stores (D9) are not built yet; Diablo II's talk never starts */
		if (pEvent->nEvent == IBLIS_QUEST_TALK && IsTowner(pEvent->szMonster))
			gpEngine->QuestTalkTaken();
		return;
	}
	if (bTalk)
		gpEngine->QuestTalkTaken();   /* Diablo's talk, not Diablo II's */
	/* the quest is each player's: a kill counts for the player who made it (Diablo's single player), a talk for the talker */
	if (!pEvent->nPlayerId)
		return;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_BUTCHER];
	const Quest tWas = q;
	if (bTalk)
		ButcherTalk(pEvent, q);
	else
		ButcherKill(pEvent, q);
	if (memcmp(&q, &tWas, sizeof(q))) {
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		TownDead(tState);
		char szLine[160];
		snprintf(szLine, sizeof(szLine), "quests: %s (%s, level %d): the Butcher's quest now active %d, var1 %d, log %d", pEvent->szPlayerName,
		    pEvent->szPlayerClass, pEvent->nPlayerLevel, q.nActive, q.nVar1, q.bLog);
		gpEngine->Log(szLine);
	}
}

/* level 15's pentagram (DRLG_L4: L4PENTA2 instead of L4PENTA once Diablo's quest is active) and its way down to 16
 * (InitL4Triggers: the open pentagram's piece 370, once Lazarus's quest is done). Diablo makes level 15 again with it
 * when the player next comes in; here the level is the game's, so its squares change where it stands (Iblis-Engine
 * 0159), when Lazarus dies and whenever the player comes into level 15 or the lair (a game made later has it closed). */
void OpenPentagram(const IblisQuestEvent *pEvent, const QuestState &tState)
{
	if (tState.aQuests[Q_DIABLO].nActive == QUEST_INIT)
		return;
	if (pEvent->nSize < (int)(offsetof(IblisQuestEvent, nGameSeed) + sizeof(unsigned int))
	    || gpEngine->nSize < (int)(offsetof(IblisEngine, QuestLevelSquare) + sizeof(void *)))
		return;
	const int nHell3 = gpEngine->LevelIdByName("Darkening - Hell 3");
	const int nHell4 = gpEngine->LevelIdByName("Darkening - Hell 4");
	int aSquares[64][4];
	const int nSquares = nHell3 > 0 ? DarkeningOpenPentagram(pEvent->nGameSeed, aSquares, 64) : 0;
	for (int i = 0; i < nSquares; i++)
		gpEngine->QuestLevelSquare(nHell3, aSquares[i][0], aSquares[i][1], aSquares[i][2], aSquares[i][3]);
	if (nHell4 > 0 && tState.aQuests[Q_BETRAYER].nActive == QUEST_DONE)
		gpEngine->ExitSet(nHell3, 1, nHell4);
}

/* quests.cpp CheckQuests, single player: on level 15, with Lazarus's quest active or done and its var1 2 or more
 * (Cain has had the staff), the red portal to his lair (level 15's exit 3, the lair's exit 0) */
void BetrayerPortal(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	const Quest &q = tState.aQuests[Q_BETRAYER];
	const int nHell3 = gpEngine->LevelIdByName("Darkening - Hell 3");
	const int nLair = gpEngine->LevelIdByName("Darkening - Lazarus' Lair");
	if (nHell3 > 0 && nLair > 0 && q.nVar1 >= 2 && (q.nActive == QUEST_ACTIVE || q.nActive == QUEST_DONE))
		gpEngine->ExitSet(nHell3, 3, nLair);
	if (pEvent->nLevelId == nHell3 || pEvent->nLevelId == nLair)
		OpenPentagram(pEvent, tState);
}

/* CreateTown, single player: the Hive is open once the Farmer's quest is done or rewarded, or the Complete Nut's
 * (Q_JERSEY, never here: he isn't placed, as Hellfire's default) */
bool HiveOpen(const QuestState &tQuests)
{
	const int nFarmer = tQuests.aQuests[Q_FARMER].nActive, nJersey = tQuests.aQuests[Q_JERSEY].nActive;
	return nFarmer == QUEST_DONE || nFarmer == QUEST_FARMER_REWARDED || nJersey == QUEST_DONE || nJersey == QUEST_FARMER_REWARDED;
}

/* SpawnRewardItem(itemid, _tx + 1, _ty): a normal item beside Lester, identified (the Rune Bomb, the Auric Amulet);
 * Hellfire gives it the town's level (0), here 1 */
static bool FarmerItem(const IblisQuestEvent *pEvent, int nItem)
{
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = DarkeningItemCode(nItem);
	tDrop.nItemLevel = 1;
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	const bool bMade = tDrop.szItem && gpEngine->QuestDrop(&tDrop, nX + 1, nY);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: Lester's %s %s at %d,%d", tDrop.szItem ? tDrop.szItem : "?", bMade ? "made" : "could not be made", nX + 1, nY);
	gpEngine->Log(szLine);
	return bMade;
}

/* TalkToTowner's Lester, single player (Hellfire 1.01's towners.cpp TOWN_FARMER; Hellfire's _qactive 1 to 3 are the
 * Darkening's QUEST_INIT to QUEST_DONE, its 10 QUEST_FARMER_REWARDED). No greeting and no menu: a text each talk.
 * - Not begun: carrying a Rune Bomb, TEXT_FARMER2 and the quest active (var1 1, in the log, its _qmsg TEXT_FARMER1);
 *   else, before dungeon level 9 has been seen and below character level 15, a text by the deepest of levels 2, 5 and 7
 *   seen (TEXT_FARMER8; 5, 7, 9), the quest left as it is; else TEXT_FARMER1, the quest active, and a Rune Bomb beside
 *   him.
 * - Active: TEXT_FARMER2 while the player carries a bomb, else TEXT_FARMER3.
 * - Done (the Hive blown open): TEXT_FARMER4, the Auric Amulet beside him, the quest out of the log, state 10.
 * - State 10: nothing (Hellfire's qt -1: no text, no sound).
 * At state 10 Lester is left out when town next loads (TownPeople, Iblis-Engine 0343). Difference from Hellfire: its
 * qtextflag (no talk while a text scrolls) isn't asked. */
void FarmerTalk(const IblisQuestEvent *pEvent)
{
	gpEngine->QuestTalkTaken();
	QuestState tVisit, tState;
	if (!ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_FARMER];
	const Quest tWas = q;
	const bool bBomb = QuestHasItem(DarkeningItemCode(IDI_RUNEBOMB));   /* PlrHasItem(p, IDI_RUNEBOMB, i) */
	int nText = -1;
	switch (q.nActive) {
	case QUEST_INIT:
		if (bBomb) {
			nText = 278;   /* TEXT_FARMER2 */
			q.nActive = QUEST_ACTIVE;
			q.nVar1 = 1;
			q.bLog = 1;
		} else if (!(tVisit.nVisited & (1u << 9)) && pEvent->nPlayerLevel < 15) {
			nText = 309;   /* TEXT_FARMER8 */
			if (tVisit.nVisited & (1u << 2))
				nText = 281;   /* TEXT_FARMER5 */
			if (tVisit.nVisited & (1u << 5))
				nText = 308;   /* TEXT_FARMER7 */
			if (tVisit.nVisited & (1u << 7))
				nText = 310;   /* TEXT_FARMER9 */
		} else {
			nText = 277;   /* TEXT_FARMER1 */
			q.nActive = QUEST_ACTIVE;
			q.nVar1 = 1;
			q.bLog = 1;
			FarmerItem(pEvent, IDI_RUNEBOMB);   /* SpawnRuneBomb(_tx + 1, _ty) */
		}
		break;
	case QUEST_ACTIVE:
		nText = bBomb ? 278 : 279;   /* TEXT_FARMER2, TEXT_FARMER3 */
		break;
	case QUEST_DONE:
		nText = 280;   /* TEXT_FARMER4 */
		FarmerItem(pEvent, IDI_AURIC);   /* SpawnRewardItem(IDI_AURIC, _tx + 1, _ty) */
		q.nActive = QUEST_FARMER_REWARDED;
		q.bLog = 0;
		break;
	default:   /* 10 */
		break;
	}
	if (nText >= 0)
		TextMessage(nText);   /* InitQTextMsg */
	if (memcmp(&q, &tWas, sizeof(q))) {
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
	}
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s talks to Lester: text %d; the Farmer's Orchard now %d, var1 %d, log %d", pEvent->szPlayerName,
	    nText, q.nActive, q.nVar1, q.bLog);
	gpEngine->Log(szLine);
}

/* InvPutItem in town (Hellfire 1.01, single player): a Rune Bomb put on the Hive's mound (squares 79 to 82, 61 to 64)
 * is used up there (nothing placed; Iblis-Engine 0337's QuestItemRemove), the Farmer's quest is done whatever it was,
 * and the Hive opens (CMD_OPENHIVE: MIS_HIVEEXP2's four explosions on 80 and 81, 62 and 63, LS_NESTXPLD; TownOpenHive).
 * The square is the one clicked (Iblis-Engine 0339), as Hellfire's cursor square. Difference: the explosions aren't
 * drawn, and their sound is played to the player once, not at the mound. Without 0337 the bomb stays on the ground. */
bool FarmerDrop(const IblisQuestEvent *pEvent)
{
	if (!HellfireOn())   /* the Hellfire switch off: no Hive to open */
		return false;
	const char *szBomb = DarkeningItemCode(IDI_RUNEBOMB);
	if (!szBomb || !pEvent->szItem || _stricmp(pEvent->szItem, szBomb))
		return false;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (nTown <= 0 || pEvent->nLevelId != nTown)
		return false;
	int nX, nY;
	DropSquare(pEvent, &nX, &nY);
	if (nX < 79 || nX > 82 || nY < 61 || nY > 64) {
		char szLine[100];
		snprintf(szLine, sizeof(szLine), "quests: the Rune Bomb dropped in town on square %d,%d, not the Hive's (79-82, 61-64)", nX, nY);
		gpEngine->Log(szLine);
		return false;
	}
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	const bool bRemoved = gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestItemRemove) + sizeof(void *)) && gpEngine->QuestItemRemove
	    && gpEngine->QuestItemRemove();
	Quest &q = tState.aQuests[Q_FARMER];
	if (q.nActive != QUEST_FARMER_REWARDED)   /* Hellfire sets QUEST_DONE even after the amulet; it changes nothing then */
		q.nActive = QUEST_DONE;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	/* MIS_HIVEEXP2 (missiles_hive_explosion): four MIS_HIVEEXP, Diablo's BigExplosion art (the pack's row
	 * d1_hive_exp, allowed in town, with no sound of its own), on squares 80,62 80,63 81,62 81,63 (Iblis-Engine 0346's
	 * QuestMissile, sent to every player), and LS_NESTXPLD, which Hellfire plays with each of the four at once: here
	 * once */
	int nMade = 0;
	if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestMissile) + sizeof(void *)) && gpEngine->QuestMissile) {
		static const int kAt[4][2] = { { 80, 62 }, { 80, 63 }, { 81, 62 }, { 81, 63 } };
		for (const auto &a : kAt)
			nMade += gpEngine->QuestMissile("d1_hive_exp", a[0], a[1]);
	}
	gpEngine->QuestSound("darkening:nestxpld");   /* LS_NESTXPLD */
	char szBoom[80];
	snprintf(szBoom, sizeof(szBoom), "quests: the Hive opened: %d of 4 explosions", nMade);
	gpEngine->Log(szBoom);
	TownWarps(pEvent);   /* the town's exit 4 and the Hive's squares */
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s's Rune Bomb at %d,%d: the Hive opens (bomb %s); the Farmer's Orchard now %d", pEvent->szPlayerName,
	    nX, nY, bRemoved ? "used up" : "left on the ground", q.nActive);
	gpEngine->Log(szLine);
	return true;
}

/* Grave Matters and the Defiler (Hellfire 1.01, single player):
 * - DefilerEnter, the first time the player comes into dungeon level 17 (PlayDungMsgs: not yet visited, pDungMsgs2 bit
 *   1): his quest active and in the log, its _qmsg 286. Hellfire's USFX_DEFILER1 here (and USFX_DEFILER3 on level 19)
 *   never shipped: silent.
 * - DefilerKill (SpawnLoot, UMT_DEFILER): his quest out of the log (Hellfire never marks it done) and the Cathedral Map
 *   where he fell (SpawnMapOfDoom: identified). Hellfire also stops his sighting line if it is still playing; not here.
 * - the map picked up (InvGetItem, IDI_MAPOFDOOM): Grave Matters active, var1 1, out of the log, and the player's line
 *   79 (PS_WARR79 and the others'), whatever the quest was (QuestPickup).
 * - BarmaidQuestTalk (TalkToTowner, TOWN_BMAID): while the player carries the map and hasn't seen dungeon level 21,
 *   each talk to Gillian shows TEXT_GRAVE8 and puts Grave Matters in the log, active, its _qmsg TEXT_GRAVE8; her store
 *   stays shut (qtextflag).
 * - GraveDrop (InvPutItem in town): the map put on the Crypt's entrance (squares 35 to 38, 20 to 24) is used up there,
 *   Grave Matters is done, IS_SARC plays and the Crypt opens (CMD_OPENCRYPT: TownOpenGrave, InitTownTriggers). As the
 *   Rune Bomb's: the square clicked counts (Iblis-Engine 0339), the sound is played to the player, and without
 *   Iblis-Engine 0337 the map stays on the ground. */
/* a sound sfxdelay ticks later (Iblis-Engine 0344's QuestSoundLater; without it, at once) */
void SoundLater(const char *szSound, int nTicks)
{
	if (gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestSoundLater) + sizeof(void *)) && gpEngine->QuestSoundLater)
		gpEngine->QuestSoundLater(szSound, nTicks);
	else
		gpEngine->QuestSound(szSound);
}

/* PlayDungMsgs (Hellfire 1.01's player.cpp), single player, the first time the character comes into a level
 * (_pLvlVisited; pDungMsgs is set with it): the player's line 40 ticks after arriving on level 1 (PS_WARR97 and the
 * others'), 5 (96, the Warrior's 96B), 9 (98) and 13 (99); Diablo's Lvl16int on level 16 when level 15 is unvisited
 * (Diablo's own bug: it checks _pLvlVisited[15], so it doesn't play after coming down from 15); line 92 30 ticks after
 * arriving on level 21. On level 17 the Defiler's quest goes active and into the log (DefilerEnter); its sounds there and
 * on level 19 (USFX_DEFILER1, USFX_DEFILER3) never shipped and play silently (rules/sounds.json "absent"). Bard and
 * Barbarian speak as the Rogue and the Warrior; a Diablo II class as the Warrior (ClassSound). nVisited: the character's
 * levels before this arrival. */
void DungeonMessage(const IblisQuestEvent *pEvent, int nDungeon, unsigned int nVisited)
{
	int nLine = 0, nTicks = 40;
	switch (nDungeon) {
	case 1: nLine = 97; break;
	case 5: nLine = 96; break;
	case 9: nLine = 98; break;
	case 13: nLine = 99; break;
	case 21: nLine = 92; nTicks = 30; break;
	case 16:
		if (!(nVisited & (1u << 15))) {
			SoundLater("darkening:lvl16int", 40);
			gpEngine->Log("quests: first time into level 16 with level 15 unseen: Lvl16int");
		}
		return;
	default:
		return;
	}
	SoundLater(ClassSound(pEvent->szPlayerClass, nLine), nTicks);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "quests: first time into level %d: the player's line %d after %d ticks", nDungeon, nLine, nTicks);
	gpEngine->Log(szLine);
}

void DefilerEnter(const IblisQuestEvent *pEvent, int nDungeon)
{
	if (nDungeon != 17)
		return;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	Quest &q = tState.aQuests[Q_DEFILER];
	q.nActive = QUEST_ACTIVE;
	q.bLog = 1;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	gpEngine->Log("quests: first time into level 17: the Defiler's quest active and in the log (his sighting is silent)");
}

void DefilerKill(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	if (pEvent->nPlayerId && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState)) {
		tState.aQuests[Q_DEFILER].bLog = 0;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
	}
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = DarkeningItemCode(IDI_MAPOFDOOM);
	tDrop.nItemLevel = 20;   /* items_get_currlevel: the Hive's fourth, dungeon level 20 */
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	const bool bMade = tDrop.szItem && gpEngine->QuestDrop(&tDrop, nX, nY);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "quests: the Defiler dead: his quest out of the log; the Cathedral Map %s at %d,%d",
	    bMade ? "made" : "could not be made", nX, nY);
	gpEngine->Log(szLine);
}

bool BarmaidQuestTalk(const IblisQuestEvent *pEvent)
{
	if (!HellfireOn())   /* the Hellfire switch off: Grave Matters isn't in the game */
		return false;
	QuestState tVisit, tState;
	if (!ReadState(pEvent->nPlayerId, 0, tVisit) || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	if ((tVisit.nVisited & (1u << 21)) || !QuestHasItem(DarkeningItemCode(IDI_MAPOFDOOM)))
		return false;
	Quest &q = tState.aQuests[Q_GRAVE];
	q.nActive = QUEST_ACTIVE;
	q.bLog = 1;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	TextMessage(274);   /* TEXT_GRAVE8 */
	gpEngine->Log("quests: Gillian sees the Cathedral Map: TEXT_GRAVE8, Grave Matters active and in the log");
	return true;
}

bool GraveDrop(const IblisQuestEvent *pEvent)
{
	if (!HellfireOn())   /* the Hellfire switch off: no Crypt to open */
		return false;
	const char *szMap = DarkeningItemCode(IDI_MAPOFDOOM);
	if (!szMap || !pEvent->szItem || _stricmp(pEvent->szItem, szMap))
		return false;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (nTown <= 0 || pEvent->nLevelId != nTown)
		return false;
	int nX, nY;
	DropSquare(pEvent, &nX, &nY);
	if (nX < 35 || nX > 38 || nY < 20 || nY > 24)
		return false;
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	const bool bRemoved = gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestItemRemove) + sizeof(void *)) && gpEngine->QuestItemRemove
	    && gpEngine->QuestItemRemove();
	tState.aQuests[Q_GRAVE].nActive = QUEST_DONE;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	gpEngine->QuestSound("darkening:sarc");   /* IS_SARC */
	TownWarps(pEvent);   /* the town's exit 5 and the Crypt's squares */
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s's Cathedral Map at %d,%d: the Crypt opens (map %s); Grave Matters done", pEvent->szPlayerName,
	    nX, nY, bRemoved ? "used up" : "left on the ground");
	gpEngine->Log(szLine);
	return true;
}

void TownWarps(const IblisQuestEvent *pEvent)
{
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	const int nLast = gpEngine->LevelIdByName("Darkening - Lazarus' Lair");   /* the 24 levels and the lair follow the town */
	if (nTown <= 0 || pEvent->nLevelId < nTown || pEvent->nLevelId > nLast)
		return;
	int aLevels[3];
	for (int i = 0; i < 3; i++)
		aLevels[i] = gpEngine->LevelIdByName(kWarps[i].szLevel);
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, 0, tState))
		return;
	const unsigned int nWas = tState.nTownWarps;
	for (int i = 0; i < 3; i++)
		if (pEvent->nLevelId == aLevels[i])
			tState.nTownWarps |= 1u << i;   /* WM_DIABTWARPUP's pTownWarps |= 1, 2, 4 */
	if (tState.nTownWarps != nWas) {
		WriteState(pEvent->nPlayerId, 0, tState);
		char szLine[120];
		snprintf(szLine, sizeof(szLine), "quests: %s's town warps now %u", pEvent->szPlayerName, tState.nTownWarps);
		gpEngine->Log(szLine);
	}
	/* Hellfire's character-level rule: open at level 10, 15 and 20 as well, for this game only (the bits stay the levels') */
	QuestState tOpen = tState;
	const bool bHellfire = HellfireOn();   /* off: the Hive and the Crypt closed in this game, their progress kept */
	if (bHellfire && pEvent->nSize >= (int)(offsetof(IblisQuestEvent, nPlayerLevel) + sizeof(int))) {
		static const int kWarpLevels[3] = { 10, 15, 20 };
		for (int i = 0; i < 3; i++)
			if (pEvent->nPlayerLevel >= kWarpLevels[i])
				tOpen.nTownWarps |= 1u << i;
	}
	for (int i = 0; i < 3; i++) {
		if (!(tOpen.nTownWarps & (1u << i)) || aLevels[i] <= 0)
			continue;
		gpEngine->ExitSet(nTown, kWarps[i].nTownExit, aLevels[i]);
		gpEngine->ExitSet(aLevels[i], 2, nTown);
	}
	QuestState tQuests;
	const bool bHive = ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tQuests) && HiveOpen(tQuests) && bHellfire;
	const int nHive = gpEngine->LevelIdByName("Darkening - Hive 1");
	if (bHive && nHive > 0) {   /* the town's exit 4 and the Hive's way up to town (exit 2) */
		gpEngine->ExitSet(nTown, 4, nHive);
		gpEngine->ExitSet(nHive, 2, nTown);
	}
	/* the Crypt: the town's exit 5 and the Crypt's way up (exit 2), once Grave Matters is done or level 21 seen */
	const bool bCrypt = bHellfire && (tQuests.aQuests[Q_GRAVE].nActive == QUEST_DONE || (tState.nVisited & (1u << 21)));
	const int nCrypt = gpEngine->LevelIdByName("Darkening - Crypt 1");
	if (bCrypt && nCrypt > 0) {
		gpEngine->ExitSet(nTown, 5, nCrypt);
		gpEngine->ExitSet(nCrypt, 2, nTown);
	}
	WormDoor(tQuests);
	ErrandHouse(tQuests);
	WoodsWay(tQuests);
	if (CutQuestsOn())
		SendLog(tQuests);   /* the cellar may have been cleared by another player */
	TownLook(tOpen, bHive, bCrypt);
	BetrayerPortal(pEvent);
}

/* T_Pass3: the town's look as the player's progress has it (Iblis-Engine 0147's square sets, tools/convert_levels.py):
 * each warp open once its pTownWarps bit is set, else its closed tile; Hellfire's Hive open once the Farmer's quest is
 * done (CreateTown: TownOpenHive, else TownCloseHive), the Crypt once Grave Matters is done or dungeon level 21 has
 * been seen (TownOpenGrave, else TownCloseGrave). */
void TownLook(const QuestState &tState, bool bHive, bool bCrypt)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestSquares) + sizeof(void *)) || !gpEngine->QuestSquares)
		return;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (nTown <= 0)
		return;
	static const char *const kSets[3] = { "catacombs", "caves", "hell" };
	for (int i = 0; i < 3; i++)
		gpEngine->QuestSquares(nTown, kSets[i], (tState.nTownWarps & (1u << i)) ? 1 : 0);
	gpEngine->QuestSquares(nTown, "hive", bHive ? 1 : 0);
	gpEngine->QuestSquares(nTown, "crypt", bCrypt ? 1 : 0);
}

/* level.populate for Old Tristram: its people on their squares, as Devilution's towners.cpp InitTowners places them
 * (InitSmith 62,63; InitHealer 55,79; InitTownDead 24,32; InitBarOwner 55,62; InitTeller 62,71; InitDrunk 71,84;
 * InitWitch 80,20; InitBarmaid 43,66; InitBoy 11,53; InitCows at TownCowX/Y facing TownCowDir; Hellfire's InitFarmer
 * 62,16). The Wounded Townsman once his quest is done and Lester at its state 10 are taken out as the player comes into
 * town (InitTowners' conditions; TownPeople, Iblis-Engine 0343). The Complete Nut and Celia, which Hellfire places only
 * with its UseCowFarmer and UseTheoQuest settings, are not placed (as Hellfire's default) */
int PlaceTown(IblisPopulateRequest *pRequest)
{
	static const IblisSpawn kTowners[] = {
		{ "darkening:town_smith", 62, 63 },
		{ "darkening:town_healer", 55, 79 },
		{ "darkening:town_deadguy", 24, 32 },
		{ "darkening:town_tavern", 55, 62 },
		{ "darkening:town_story", 62, 71 },
		{ "darkening:town_drunk", 71, 84 },
		{ "darkening:town_witch", 80, 20 },
		{ "darkening:town_bmaid", 43, 66 },
		{ "darkening:town_pegboy", 11, 53 },
		{ "darkening:town_cow_sw", 58, 16 },
		{ "darkening:town_cow_nw", 56, 14 },
		{ "darkening:town_cow_n", 59, 20 },
		{ "darkening:town_farmer", 62, 16 },
	};
	pRequest->nSpawns = 0;
	for (const IblisSpawn &t : kTowners)
		pRequest->pSpawns[pRequest->nSpawns++] = t;
	if (RiverOfFlame() > 0) {   /* Tremain, the cut priest, by the church (Shadowfang's quest) */
		static const IblisSpawn tPriest = { "darkening:town_priest", 29, 36 };
		pRequest->pSpawns[pRequest->nSpawns++] = tPriest;
	}
	return 1;
}

} // namespace

/* the Spectral Elixir (UseItem, IMISC_SPECELIX): +3 to Strength, Magic, Dexterity and Vitality, used up. Diablo's
 * itemdat leaves it unusable (iUsable FALSE) until Adria has seen it (TalkToTowner's TEXT_MUSH12, the Black Mushroom
 * done): before that it stays, with the player's "I can't". Hellfire's flag is the program's, so it lasts into a later
 * game (the BUGFIX devilution notes); here it is the character's quest, done. The stats through Iblis-Engine 0341. */
int DrinkSpectralElixir(const IblisItemUse *pUse)
{
	QuestState tState;
	if (!ReadState(pUse->nUserId, pUse->nDifficulty, tState) || tState.aQuests[Q_MUSHROOM].nActive != QUEST_DONE)
		return 2;
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, UserAddStat) + sizeof(void *)) || !gpEngine->UserAddStat
	    || !gpEngine->UserAddStat(0, 3))   /* strength; 0 before Iblis-Engine 0341 (no user for an item use) */
		return 2;
	gpEngine->UserAddStat(1, 3);   /* energy: Diablo's Magic */
	gpEngine->UserAddStat(2, 3);   /* dexterity */
	gpEngine->UserAddStat(3, 3);   /* vitality */
	gpEngine->Log("quests: the Spectral Elixir drunk: +3 to every attribute");
	return 1;
}

/* Wirt's strange book, once it can be read (errands.h): a skill point, as these classes have no spellbooks */
int ReadStrangeBook(const IblisItemUse *)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, UserAddStat) + sizeof(void *)) || !gpEngine->UserAddStat || !gpEngine->UserAddStat(5, 1))
		return 2;
	gpEngine->Log("quests: Wirt's strange book read: a skill point");
	return 1;
}

void RegisterQuests(const IblisEngine *pEngine)
{
	if (pEngine->nSize < (int)(offsetof(IblisEngine, QuestText) + sizeof(void *)))
		return;
	pEngine->Register("quest.event", "darkening.quests", (void *)&QuestEvent);
	pEngine->Register("level.populate", "darkening.town", (void *)&PlaceTown);
	pEngine->Register("item.use", "d14", (void *)&DrinkSpectralElixir);   /* the Spectral Elixir's code (mod/excel/misc.txt) */
	pEngine->Register("monster.ai", "dktrader", (void *)&TraderMind);
	pEngine->Register("item.use", "dt2", (void *)&ReadStrangeBook);
}

/* the lever on level 14 has opened the way to the River of Flame in this game */
bool DarkeningErrandChest(unsigned int nSeed)
{
	return ErrandChests().count(nSeed) != 0;
}
bool DarkeningForgeWay(unsigned int nSeed)
{
	return ShadowGames()[nSeed].bWay;
}
