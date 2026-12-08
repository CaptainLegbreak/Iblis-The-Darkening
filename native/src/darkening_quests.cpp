/* The Darkening's quests in native code, on Iblis Engine's quest pieces (its docs/QUESTS.md, framework step D8).
 *
 * So far Diablo's town warps (not a quest in Diablo, but the same kind of per-character progress): Diablo's stairs up
 * to town on dungeon levels 5, 9 and 13 (WM_DIABTWARPUP) set a bit of the player's pTownWarps (1, 2, 4), and in town
 * InitTownTriggers then opens the matching warp down (49,21 to the Catacombs, 17,69 to the Caves, 41,80 to Hell).
 * Here each is a linked pair of exits (the town's exit 1 to 3, the level's exit 2), which the engine opens both ways:
 * - the bit is set when the player comes into level 5, 9 or 13 (Diablo: when he takes its stairs up; the pair makes
 *   them one way, so they open with the level);
 * - each time he comes into one of the Darkening's places, the pairs of his bits are opened in the game (ExitSet), as
 *   InitTownTriggers does on each visit to town.
 * Differences from Diablo: in a game with several players, one player's warps open for all (the engine's exits are the
 * game's); Diablo's multiplayer opens all three for everyone. Hellfire's character-level rule (10, 15, 20) waits for
 * the Hellfire switch (D10).
 * The bits are kept with the character, in the mod's state block of difficulty 0 (Diablo's pTownWarps is the
 * character's, whatever the game). */
#include "IblisModApi.h"
#include <stdio.h>
#include <string.h>

extern const IblisEngine *gpEngine;

namespace {

const char *const kModId = "iblis-darkening";

/* the character's quest state, as kept (its version first, so later quests can grow it) */
struct QuestState {
	unsigned int nVersion;   /* 1 */
	unsigned int nTownWarps; /* Diablo's pTownWarps: 1 Catacombs, 2 Caves, 4 Hell */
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

bool ReadState(unsigned int nPlayerId, QuestState &tState)
{
	memset(&tState, 0, sizeof(tState));
	const int nSize = gpEngine->StateRead(kModId, nPlayerId, 0, &tState, sizeof(tState));
	if (nSize < 0)
		return false;   // no such player
	if (nSize < (int)sizeof(unsigned int) || tState.nVersion != 1)
		memset(&tState, 0, sizeof(tState));
	tState.nVersion = 1;
	return true;
}

void QuestEvent(const IblisQuestEvent *pEvent)
{
	if (pEvent->nEvent != IBLIS_QUEST_ENTER || !pEvent->nPlayerId)
		return;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram");
	const int nLast = gpEngine->LevelIdByName("Darkening - Crypt 4");   /* the 24 levels follow the town, in order */
	if (nTown <= 0 || pEvent->nLevelId < nTown || pEvent->nLevelId > nLast)
		return;
	int aLevels[3];
	for (int i = 0; i < 3; i++)
		aLevels[i] = gpEngine->LevelIdByName(kWarps[i].szLevel);
	QuestState tState;
	if (!ReadState(pEvent->nPlayerId, tState))
		return;
	const unsigned int nWas = tState.nTownWarps;
	for (int i = 0; i < 3; i++)
		if (pEvent->nLevelId == aLevels[i])
			tState.nTownWarps |= 1u << i;   /* WM_DIABTWARPUP's pTownWarps |= 1, 2, 4 */
	if (tState.nTownWarps != nWas) {
		gpEngine->StateWrite(kModId, pEvent->nPlayerId, 0, &tState, sizeof(tState));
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
}

} // namespace

void RegisterQuests(const IblisEngine *pEngine)
{
	pEngine->Register("quest.event", "darkening.quests", (void *)&QuestEvent);
}
