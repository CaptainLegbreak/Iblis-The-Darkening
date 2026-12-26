/* The Monk's designed skills in the build of the classes as Diablo II classes (docs/CLASS_TREES.md, "The Monk's skills").
 *
 * Part of the Darkening's native code: Sustainable Use License (native/LICENSE.md). */
#include <math.h>
#include <stddef.h>
#include <stdio.h>

#include "IblisModApi.h"
#include "strength.h"

static const IblisEngine *gpEngine;

/* Open Hand, on what Hellfire has its Monk do (devilution's CalcPlrItemVals, StartAttack): with a staff or nothing in his hands he strikes faster, 10
 * percent at the first rank towards 40, and harder, 20 percent and 6 more a rank; and without body armour he has half his level more defence for each
 * rank. The stat is the rank. pMemory[0]: what the state was given for */
static void OpenHand(IblisWornEffect *p)
{
	static const char *const kState = "darkening_openhanded";
	if (p->nEvent != IBLIS_WORN_SECOND && p->nEvent != IBLIS_WORN_SWITCH)
		return;
	const int nRank = p->nEffect, nLevel = gpEngine->WornStat("level", 0);
	const bool bHands = gpEngine->WornItemType("staf") || !gpEngine->WornItemType("weap");
	const bool bBare = !gpEngine->WornWears("tors");
	const int nKey = !bHands && !bBare ? 0 : 1 + (bHands ? 1 : 0) + (bBare ? 2 : 0) + nRank * 8 + nLevel * 1024;
	const int nLeft = gpEngine->WornStateLeft(kState);
	if (nKey == p->pMemory[0] && (!nKey || nLeft > 25 * 60))
		return;
	if (nLeft > 0)
		gpEngine->WornState(kState, 0, 0);
	p->pMemory[0] = nKey;
	if (!nKey)
		return;
	char szStats[112];
	snprintf(szStats, sizeof(szStats), "attackrate=%d;damagepercent=%d;armorclass=%d", bHands ? 10 + 30 * (110 * nRank / (nRank + 6)) / 100 : 0,
	    bHands ? 20 + 6 * (nRank - 1) : 0, bBare ? nRank * nLevel / 2 : 0);
	gpEngine->WornState(kState, 25 * 3600, szStats);
}

/* Sweeping Palm: a blow of his open hand that takes in everything in the half circle before him, five sub-tiles out, with his gloves' damage whatever he
 * holds, 12 percent harder a rank and 10 percent surer to hit, 5 more a rank; what it hits is slowed for three seconds */
static int SweepingPalm(const IblisSkillCast *p)
{
	int nX = p->nTargetX, nY = p->nTargetY;
	if (nX == p->nX && nY == p->nY)
		nX++, nY++;   /* at his own feet: before him as he is drawn */
	IblisFoundUnit aUnits[32];
	const int nRank = p->nSkillLevel, nFound = gpEngine->SkillFront(nX, nY, 5, 32, aUnits, 32);
	const int nSlow = 20 + 30 * (110 * nRank / (nRank + 6)) / 100;
	char szStats[64];
	snprintf(szStats, sizeof(szStats), "velocitypercent=-%d;attackrate=-%d", nSlow, nSlow);
	int nHit = 0;
	for (int i = 0; i < nFound; i++)
		if (gpEngine->SkillPalmHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 12 * (nRank - 1), 10 + 5 * (nRank - 1)) >= 0) {
			nHit++;
			gpEngine->SkillStates(aUnits[i].nUnitType, aUnits[i].nUnitId, "darkening_swept", 75, szStats, 0, 0, 0);
		}
	char szText[80];
	snprintf(szText, sizeof(szText), "d1s_sweep_arc%d", (int)lround(atan2((double)(nY - p->nY), (double)(nX - p->nX)) * 8 / 3.14159265) & 15);
	gpEngine->SkillMissile(szText, p->nX, p->nY, p->nX, p->nY);
	snprintf(szText, sizeof(szText), "Sweeping Palm: %d hit of %d", nHit, nFound);
	gpEngine->Log(szText);
	return 1;
}

/* called from IblisModInit */
void RegisterMonk(const IblisEngine *pEngine)
{
	gpEngine = pEngine;
	if (!Strength().bOn || pEngine->nSize < (int)(offsetof(IblisEngine, WornWears) + sizeof(void *)))
		return;
	pEngine->Register("worn.effect", "worn:darkening_openhand", (void *)&OpenHand);
	pEngine->Register("skill.cast", "darkening:Sweeping Palm", (void *)&SweepingPalm);
}
