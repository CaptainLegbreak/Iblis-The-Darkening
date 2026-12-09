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
 *   Differences from Diablo: the townsman stays in town once the quest is done (Diablo leaves him out when town is
 *   made again: InitTowners), as the town's people are placed when the game makes the town, not per player.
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
 * game's); Diablo's multiplayer opens all three for everyone. Hellfire's character-level rule (10, 15, 20) waits for
 * the Hellfire switch (D10).
 * The bits are kept with the character, in the mod's state block of difficulty 0 (Diablo's pTownWarps is the
 * character's, whatever the game). */
#include "IblisModApi.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>

extern const IblisEngine *gpEngine;

namespace {

const char *const kModId = "iblis-darkening";

/* the character's quest state, as kept (its version first, so later quests can grow it): one block per difficulty;
 * the town warps are read from and kept in difficulty 0's (Diablo's pTownWarps is the character's) */
enum { QUEST_INIT = 0, QUEST_ACTIVE = 1, QUEST_DONE = 2 };   /* Diablo's _qactive (its QUEST_NOTAVAIL never: every
                                                                quest is in every game, owner 2026-12-02) */
struct Quest {
	unsigned char nActive;   /* _qactive */
	unsigned char nVar1;     /* _qvar1 */
	unsigned char bLog;      /* _qlog: in the quest log */
	unsigned char nPad;
};
enum { Q_BUTCHER = 6 };   /* Diablo's quest ids (Devilution enums.h quest_id) */
struct QuestState {
	unsigned int nVersion;   /* 2 (1: the town warps alone) */
	unsigned int nTownWarps; /* Diablo's pTownWarps: 1 Catacombs, 2 Caves, 4 Hell */
	Quest aQuests[24];       /* by Diablo's quest id */
};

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

bool ReadState(unsigned int nPlayerId, int nDifficulty, QuestState &tState)
{
	memset(&tState, 0, sizeof(tState));
	const int nSize = gpEngine->StateRead(kModId, nPlayerId, nDifficulty, &tState, sizeof(tState));
	if (nSize < 0)
		return false;   // no such player
	if (nSize < (int)(2 * sizeof(unsigned int)) || (tState.nVersion != 1 && tState.nVersion != 2))
		memset(&tState, 0, sizeof(tState));
	else if (tState.nVersion == 1)   /* the town warps alone: no quests yet */
		memset(tState.aQuests, 0, sizeof(tState.aQuests));
	tState.nVersion = 2;
	return true;
}

void WriteState(unsigned int nPlayerId, int nDifficulty, const QuestState &tState)
{
	gpEngine->StateWrite(kModId, nPlayerId, nDifficulty, &tState, sizeof(tState));
}

/* the player's own line for a quest moment, by his class (Devilution: PS_WARR8, PS_ROGUE8, PS_MAGE8, PS_MONK8 for 8;
 * the same with 80 and so on): the sounds.txt row "darkening:<class file><n>" */
const char *ClassSound(const char *szClass, int nLine)
{
	static char szSound[48];
	const char *szFile = "warior";   /* a Diablo II class speaks as the Warrior */
	if (szClass && (strstr(szClass, "rog") || strstr(szClass, "Rog")))
		szFile = "rogue";
	else if (szClass && (strstr(szClass, "sor") || strstr(szClass, "Sor")))
		szFile = "mage";
	else if (szClass && (strstr(szClass, "mon") || strstr(szClass, "Mon")))
		szFile = "monk";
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
		QuestMessage("darkening:text:63", "darkening:wound01", 5);   /* TEXT_BUTCH9 (textdat.inc: speed 5, TSFX_WOUND) */
	}
}

void ButcherKill(const IblisQuestEvent *pEvent, Quest &q)
{
	q.nActive = QUEST_DONE;
	if (pEvent->nPlayerId)
		gpEngine->QuestSound(ClassSound(pEvent->szPlayerClass, 80));   /* PS_WARR80 */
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

/* one of Old Tristram's people (a "darkening:town_" monstats Id, as the talk event names it, case aside) */
bool IsTowner(const char *szId)
{
	static const char kPrefix[] = "darkening:town_";
	for (int i = 0; kPrefix[i]; i++)
		if (!szId || tolower((unsigned char)szId[i]) != kPrefix[i])
			return false;
	return true;
}
void TownLook(const QuestState &tState);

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
	{ Q_BUTCHER, "darkening:ui:quests.global.6", "darkening:text:63", "darkening:wound01", 5 },   /* TEXT_BUTCH9 */
};

/* TownDead: the townsman is the Slain Townsman for the rest of the game once the Butcher's quest has begun */
void TownDead(const QuestState &tState)
{
	const Quest &q = tState.aQuests[Q_BUTCHER];
	if (q.nActive == QUEST_INIT || (q.nActive == QUEST_ACTIVE && !q.bLog))
		return;
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestMonsterSwap) + sizeof(void *)) || !gpEngine->QuestMonsterSwap)
		return;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (nTown > 0)
		gpEngine->QuestMonsterSwap(nTown, "darkening:town_deadguy", "darkening:town_deadguy_slain");
}

void SendLog(const QuestState &tState)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestLogSet) + sizeof(void *)) || !gpEngine->QuestLogSet)
		return;
	for (const LogLine &l : kLog) {
		const Quest &q = tState.aQuests[l.nQuest];
		gpEngine->QuestLogSet(l.szName, l.nQuest, q.nActive == QUEST_ACTIVE && q.bLog, l.szText, l.szSound, l.nSpeed);
	}
}

void QuestEvent(const IblisQuestEvent *pEvent)
{
	if (pEvent->nSize < (int)(offsetof(IblisQuestEvent, nPlayerLevel) + sizeof(int)))
		return;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && pEvent->nPlayerId) {
		TownWarps(pEvent);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_JOIN && pEvent->nPlayerId) {
		QuestState tJoined;
		if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tJoined)) {
			SendLog(tJoined);
			TownDead(tJoined);
		}
		return;
	}
	const bool bTalk = pEvent->nEvent == IBLIS_QUEST_TALK && pEvent->nPlayerId && (IsMonster(pEvent->szMonster, "darkening:town_deadguy")
	    || IsMonster(pEvent->szMonster, "darkening:town_deadguy_slain"));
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

void TownWarps(const IblisQuestEvent *pEvent)
{
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	const int nLast = gpEngine->LevelIdByName("Darkening - Crypt 4");   /* the 24 levels follow the town, in order */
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
	for (int i = 0; i < 3; i++) {
		if (!(tState.nTownWarps & (1u << i)) || aLevels[i] <= 0)
			continue;
		gpEngine->ExitSet(nTown, kWarps[i].nTownExit, aLevels[i]);
		gpEngine->ExitSet(aLevels[i], 2, nTown);
	}
	TownLook(tState);
}

/* T_Pass3: the town's look as the player's progress has it (Iblis-Engine 0147's square sets, tools/convert_levels.py):
 * each warp open once its pTownWarps bit is set, else its closed tile; Hellfire's Hive and Crypt open (TownOpenHive,
 * TownOpenGrave). Difference from Hellfire: the Hive and the Crypt are open from the start, as their ways in were
 * before; their conditions (the Farmer's or Jersey's quest done; the grave's quest done or level 21 visited) come
 * with those quests. */
void TownLook(const QuestState &tState)
{
	if (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestSquares) + sizeof(void *)) || !gpEngine->QuestSquares)
		return;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	if (nTown <= 0)
		return;
	static const char *const kSets[3] = { "catacombs", "caves", "hell" };
	for (int i = 0; i < 3; i++)
		gpEngine->QuestSquares(nTown, kSets[i], (tState.nTownWarps & (1u << i)) ? 1 : 0);
	gpEngine->QuestSquares(nTown, "hive", 1);
	gpEngine->QuestSquares(nTown, "crypt", 1);
}

/* level.populate for Old Tristram: its people on their squares, as Devilution's towners.cpp InitTowners places them
 * (InitSmith 62,63; InitHealer 55,79; InitTownDead 24,32; InitBarOwner 55,62; InitTeller 62,71; InitDrunk 71,84;
 * InitWitch 80,20; InitBarmaid 43,66; InitBoy 11,53; InitCows at TownCowX/Y facing TownCowDir; Hellfire's InitFarmer
 * 62,16). Differences from Diablo: the Wounded Townsman stays once his quest is done (InitTowners leaves him out), as
 * the town is made per game and not per player; Lester stays whatever the Farmer's quest (Hellfire leaves him out at
 * its state 10); the Complete Nut and Celia, which Hellfire places only with its UseCowFarmer and UseTheoQuest
 * settings, are not placed (as Hellfire's default) */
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
	return 1;
}

} // namespace

void RegisterQuests(const IblisEngine *pEngine)
{
	if (pEngine->nSize < (int)(offsetof(IblisEngine, QuestText) + sizeof(void *)))
		return;
	pEngine->Register("quest.event", "darkening.quests", (void *)&QuestEvent);
	pEngine->Register("level.populate", "darkening.town", (void *)&PlaceTown);
}
