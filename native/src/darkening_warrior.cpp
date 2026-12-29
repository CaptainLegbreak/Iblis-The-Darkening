/* The Warrior's passive skills in the build of the classes as Diablo II classes (docs/CLASS_TREES.md, "The Warrior's skills"): each is
 * a stat its passive state gives him, asked about as a worn item's effect is (Iblis-Engine 0505's worn.effect, 0606's commands).
 *
 * Part of the Darkening's native code: Sustainable Use License (native/LICENSE.md). */
#include <stddef.h>
#include <stdio.h>

#include "IblisModApi.h"
#include "strength.h"

static const IblisEngine *gpEngine;

static const int kReady = 5 * 25, kAgain = 8 * 25;
static const char *const kReadyState = "darkening_arsenalready";

/* Arsenal: for five seconds after he changes weapons his first melee blow that lands does the stat's percent more; not again within
 * eight seconds of the change that readied it. pMemory[0]: the frame from which a change readies it again */
static void Arsenal(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_SWITCH) {
		if ((int)p->nFrame >= p->pMemory[0] && gpEngine->WornState(kReadyState, kReady, 0))
			p->pMemory[0] = (int)p->nFrame + kAgain;
	} else if (p->nEvent == IBLIS_WORN_HIT && !p->bMissile && gpEngine->WornStateLeft(kReadyState) > 0) {
		gpEngine->WornState(kReadyState, 0, 0);
		gpEngine->WornOverlay("doubledamage1", 1);   /* Diablo II's own sign of Concentrate's harder blow, on whom he struck */
		p->nPercent = 100 + p->nEffect;
	}
}

/* Butcher's Reckoning: each kill while he rages puts off the rage's end, and the weakness after it, by the stat's frames, to at most
 * half a minute from now. Penance's endless rage has no end to put off */
static void Reckoning(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_KILL)
		gpEngine->WornStateLonger("darkening_bloodboil", p->nEffect, 30 * 25);
}

/* Headsman's Blow: a melee blow of that skill does twice its damage to an enemy with less than a quarter of its life left, no champion, unique one or boss */
static unsigned int gnHeadsmanFrame, gnHeadsmanTarget;   /* the last blow doubled: a unit shows one sign a frame, and Rout leaves it this one */
static void Headsman(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_HIT || p->bMissile || p->bTargetGreat || p->nTargetLife <= 0 || (long long)p->nTargetLife * 4 >= p->nTargetMaxLife
	    || !gpEngine->WornSkill("darkening:Headsman's Blow"))
		return;
	p->nPercent *= 2;
	gpEngine->WornOverlay("darkening_headsman", 1);
	gnHeadsmanFrame = p->nFrame;
	gnHeadsmanTarget = p->nTargetId;
}

/* Rout (the Fallen, who run when one of them dies: monster.cpp M_FallenFear): a kill of his, 20 percent of the time and 2 more a rank, frightens the enemies
 * within four squares of the dead, for the fear's own row's time. The stat is the rank */
static int RoutChance(int nRank) { return 18 + 2 * nRank; }
static void Rout(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_KILL || gpEngine->WornRandom(100) >= RoutChance(p->nEffect))
		return;
	if (gpEngine->CastAs("darkening:Rout's Fear", p->nEffect, 1, 0, 0) && (p->nFrame != gnHeadsmanFrame || p->nTargetId != gnHeadsmanTarget))
		gpEngine->WornOverlay("darkening_rout", 1);
}

/* Stone Skin: a blow on the stone does nothing, and the last it takes (the stat) wakes him, as the first does a gargoyle (monster.cpp
 * CheckMonsterHit). pMemory[0]: the blows this stone has taken; [1]: the frame of the first, none later than ten seconds before now */
static void Stone(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_STRUCK || gpEngine->WornStateLeft("darkening_stoneskin") <= 0)
		return;
	p->nPercent = 0;
	if (!p->pMemory[0] || (int)p->nFrame > p->pMemory[1] + 250) {
		p->pMemory[0] = 0;
		p->pMemory[1] = (int)p->nFrame;
	}
	if (++p->pMemory[0] >= p->nEffect) {
		char szLine[96];
		snprintf(szLine, sizeof(szLine), "Stone Skin: blow %d wakes him, life %d of %d", p->pMemory[0], p->nLife / 256, p->nMaxLife / 256);
		gpEngine->Log(szLine);
		gpEngine->WornState("darkening_stoneskin", 0, 0);
		p->pMemory[0] = 0;
	}
}

/* Bastion: each blow he blocks under Shield Wall takes 5 percent more off the damage he takes (Fade's stat), to at most the skill's, until
 * Shield Wall ends; cast again before that, it goes on. Half of it and all of it show beside Shield Wall's sign. pMemory[0]: the percent */
static void Bastion(IblisWornEffect *p)
{
	static const char *const kUp = "darkening_bastionup";
	static const char *const kSigns[2] = { "darkening_bastionhalf", "darkening_bastionfull" };
	if (p->nEvent != IBLIS_WORN_BLOCK && p->nEvent != IBLIS_WORN_SECOND)
		return;
	const int nLeft = gpEngine->WornStateLeft("darkening_shieldwall");
	if (p->nEvent == IBLIS_WORN_SECOND) {   /* Shield Wall cast again: what he has built up lasts as long */
		if (nLeft > gpEngine->WornStateLeft(kUp) && gpEngine->WornStateLonger(kUp, nLeft, nLeft) > 0)
			for (const char *szSign : kSigns)
				gpEngine->WornStateLonger(szSign, nLeft, nLeft);
		return;
	}
	if (nLeft <= 0)
		return;
	const int nOld = gpEngine->WornStateLeft(kUp) > 0 ? p->pMemory[0] : 0;
	const int nNow = nOld + 5 < p->nEffect ? nOld + 5 : p->nEffect;
	p->pMemory[0] = nNow;
	char szText[96];
	snprintf(szText, sizeof(szText), "damageresist=%d", nNow);
	gpEngine->WornState(kUp, nLeft, szText);
	for (int i = 0; i < 2; i++)
		if (nNow * 2 >= p->nEffect * (i + 1) && gpEngine->WornStateLonger(kSigns[i], nLeft, nLeft) <= 0)
			gpEngine->WornState(kSigns[i], nLeft, 0);
	if (nNow != nOld) {
		snprintf(szText, sizeof(szText), "Bastion: %d percent of %d, for %d frames", nNow, p->nEffect, nLeft);
		gpEngine->Log(szText);
	}
}

/* called from IblisModInit */
void RegisterWarrior(const IblisEngine *pEngine)
{
	gpEngine = pEngine;
	if (!Strength().bOn || pEngine->nSize < (int)(offsetof(IblisEngine, WornOverlay) + sizeof(void *)))
		return;
	pEngine->Register("worn.effect", "worn:darkening_arsenal", (void *)&Arsenal);
	pEngine->Register("worn.effect", "worn:darkening_reckoning", (void *)&Reckoning);
	pEngine->Register("worn.effect", "worn:darkening_stone", (void *)&Stone);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornSkill) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_headsman", (void *)&Headsman);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, CastAs) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_rout", (void *)&Rout);
	pEngine->Register("worn.effect", "worn:darkening_bastion", (void *)&Bastion);
}
