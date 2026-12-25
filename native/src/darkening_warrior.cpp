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

/* called from IblisModInit */
void RegisterWarrior(const IblisEngine *pEngine)
{
	gpEngine = pEngine;
	if (!Strength().bOn || pEngine->nSize < (int)(offsetof(IblisEngine, WornOverlay) + sizeof(void *)))
		return;
	pEngine->Register("worn.effect", "worn:darkening_arsenal", (void *)&Arsenal);
	pEngine->Register("worn.effect", "worn:darkening_reckoning", (void *)&Reckoning);
	pEngine->Register("worn.effect", "worn:darkening_stone", (void *)&Stone);
}
