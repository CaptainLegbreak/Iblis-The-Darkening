/* The Warrior's passive skills in the build of the classes as Diablo II classes (docs/CLASS_TREES.md, "The Warrior's skills"): each is
 * a stat its passive state gives him, asked about as a worn item's effect is (Iblis-Engine 0505's worn.effect, 0606's commands).
 *
 * Part of the Darkening's native code: Sustainable Use License (native/LICENSE.md). */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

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

/* Rallying Yell (the Fallen Ones' cry): he and his allies within reach, players, mercenaries and pets, get back a part of their life and strike faster for twelve
 * seconds. The skill's text (tools/spell_pack.py) has these numbers too */
static int YellHeals(int nRank) { return 3 + (nRank - 1) * 9 / 19; }
static int YellSpeed(int nRank) { return 10 + (nRank - 1) * 20 / 19; }
static int YellReach(int nRank) { return 12 + nRank / 2; }   /* sub-tiles, Challenge's */
static int YellOn(int nType, unsigned int nId, int nRank)
{
	char szStats[32];
	int nLife = 0, nMaxLife = 0;
	if (!gpEngine->SkillUnitLife(nType, nId, &nLife, &nMaxLife) || nLife <= 0)
		return 0;
	gpEngine->SkillHeal(nType, nId, nMaxLife * YellHeals(nRank) / 100 + 1, 0);
	snprintf(szStats, sizeof(szStats), "attackrate=%d", YellSpeed(nRank));
	return gpEngine->SkillStates(nType, nId, "darkening_yell", 300, szStats, NULL, 0, 0);
}
static int RallyingYell(const IblisSkillCast *p)
{
	IblisFoundUnit aUnits[64];
	const int nFound = gpEngine->SkillAllies(YellReach(p->nSkillLevel), aUnits, 64);
	const int nDone = YellOn(p->nCasterType, p->nCasterId, p->nSkillLevel);
	for (int i = 0; i < nFound; i++)
		YellOn(aUnits[i].nUnitType, aUnits[i].nUnitId, p->nSkillLevel);
	return nDone;
}

/* Warlord's Due: he pays 15 percent of his life (never the last of it), and for ten seconds he and the dead raised by King's Guard, Fallen Knight and The Mad
 * King (a party's other Warrior's too) deal more damage */
static int DueDamage(int nRank) { return 35 + 5 * nRank; }
static int WarlordsDue(const IblisSkillCast *p)
{
	char szStats[32];
	snprintf(szStats, sizeof(szStats), "damagepercent=%d", DueDamage(p->nSkillLevel));
	if (!gpEngine->SkillStates(p->nCasterType, p->nCasterId, "darkening_due", 250, szStats, NULL, 0, 0))
		return 0;
	gpEngine->SkillLifeCost(p->nMaxLife * 15 / 100);
	IblisFoundUnit aUnits[64];
	const int nFound = gpEngine->SkillAllies(40, aUnits, 64);
	for (int i = 0; i < nFound; i++) {
		const char *szClass = NULL;
		if (gpEngine->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, &szClass) >= 0 && szClass
		    && (!strcmp(szClass, "darkening_guard_pet") || !strcmp(szClass, "darkening_knight_pet") || !strcmp(szClass, "darkening_king_pet")))
			gpEngine->SkillStates(aUnits[i].nUnitType, aUnits[i].nUnitId, "darkening_due", 250, szStats, NULL, 0, 0);
	}
	return 1;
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

/* The Rogue's Backstab (the Hidden, who strike out of nowhere): a melee blow at an enemy that has its back to her, within 67 degrees of straight behind, or
 * her first within three seconds of being unseen, does half its damage more and 10 percent more a rank (the stat). A kill with one earns a trap point, as a
 * trap disarmed does, with or without Trap Disarm. pMemory[0]: the frame she was last unseen in, whose blow is struck; [1]: the frame of that blow (Quick
 * Cut's second counts with the first); [2], [3]: whom the last backstab struck, and its frame */
static unsigned int gnBackstabFrame, gnBackstabTarget;   /* its sign: a unit shows one a frame */
static int BackstabDamage(int nRank) { return 40 + 10 * nRank; }
static bool BackstabSign(const IblisWornEffect *p) { return gnBackstabFrame == p->nFrame && gnBackstabTarget == p->nTargetId; }
static void Backstab(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_KILL && p->nTargetType == IBLIS_UNIT_MONSTER && p->pMemory[2] == (int)p->nTargetId + 1 && p->pMemory[3] == (int)p->nFrame) {
		p->pMemory[2] = 0;
		const int nCloak = gpEngine->WornStat("item_d1trappoints", 0);   /* a Trapper's cloak 1, Cutpurse's Mantle 2: darkening_spells.cpp TrapPoint */
		gpEngine->WornCharges("darkening_trappoints", NULL, 1, 3 + nCloak, nCloak >= 2 ? 250 : 375);
	}
	if (p->nEvent != IBLIS_WORN_HIT || p->bMissile)
		return;
	bool bUnseen = false;
	if (p->nUnseenAgo >= 0 && p->nUnseenAgo <= 75) {
		const int nSeen = (int)p->nFrame - p->nUnseenAgo;
		if (p->pMemory[0] != nSeen) {
			p->pMemory[0] = nSeen;
			p->pMemory[1] = (int)p->nFrame;
		}
		bUnseen = (int)p->nFrame - p->pMemory[1] <= 12;
	}
	if (p->nTargetTurn < 20 && !bUnseen)
		return;
	p->nPercent = 100 + BackstabDamage(p->nEffect);
	p->pMemory[2] = (int)p->nTargetId + 1;
	p->pMemory[3] = (int)p->nFrame;
	gpEngine->WornOverlay("doubledamage1", 1);   /* Diablo II's own sign of a harder blow, as Arsenal's */
	gnBackstabFrame = p->nFrame;
	gnBackstabTarget = p->nTargetId;
}

/* The Rogue's Quick Cut: each cut does 75 percent of what her blow would, and 5 more a rank (the stat); a glint where it lands */
static void QuickCut(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_HIT || p->bMissile || !gpEngine->WornSkill("darkening:Quick Cut"))
		return;
	p->nPercent = p->nPercent * (70 + 5 * p->nEffect) / 100;
	if (!BackstabSign(p))
		gpEngine->WornOverlay("darkening_quickcut", 1);
}

/* The Rogue's Thousand Cuts: a glint on each wound, as Quick Cut's; the cuts and the dashes are the engine's (its skills.txt DashOn, Iblis-Engine 0645) */
static void ThousandCuts(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_HIT && !p->bMissile && gpEngine->WornSkill("darkening:Thousand Cuts") && !BackstabSign(p))
		gpEngine->WornOverlay("darkening_quickcut", 1);
}

/* The Rogue's Venom Edge: while it is on her blade each melee blow of hers that lands poisons too, 10 points over four seconds, 300 at the 20th rank (the
 * skill's text, tools/spell_pack.py VENOM, has these numbers too). The stat is the rank. Drops fly from the wound; a quick cut shows its glint instead */
static int VenomDamage(int nRank) { return 10 + (nRank - 1) * (nRank + 9) * 10 / 19; }
static void VenomEdge(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_HIT || p->bMissile)
		return;
	gpEngine->WornPoison(VenomDamage(p->nEffect) * 256, 4 * 25);
	if (!BackstabSign(p) && !gpEngine->WornSkill("darkening:Quick Cut") && !gpEngine->WornSkill("darkening:Thousand Cuts"))
		gpEngine->WornOverlay("darkening_venomhit", 1);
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

/* The Rogue's Succubus' Kiss: each melee blow of hers that lands steals 4 percent of its damage as life, 14 at the 20th rank (the stat), by Diablo II's rules */
static void SuccubusKiss(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_HIT && !p->bMissile)
		gpEngine->WornLeech(4 + (p->nEffect - 1) * 10 / 19);
}

/* The Rogue's Fade (the Counselors, who fade and are elsewhere): she is gone in a puff of smoke and back towards where it was cast, up to six squares off, twelve
 * at the 20th rank, never past what she sees; no closer than a square and a half, which is no way at all. It doesn't end her Invisibility. The skill's text
 * (tools/spell_pack.py) has these numbers too */
static int FadeSquares(int nRank) { return 6 + (nRank - 1) * 6 / 19; }
static int FadeCast(const IblisSkillCast *p)
{
	int nX = 0, nY = 0;
	if (gpEngine->SkillSight(p->nTargetX, p->nTargetY, 2 * FadeSquares(p->nSkillLevel), &nX, &nY) < 3 || !gpEngine->SkillMove(nX, nY))
		return 0;
	gpEngine->SkillMissile("d1s_fade_smoke", p->nX, p->nY, p->nX, p->nY);
	gpEngine->SkillMissile("d1s_fade_smoke", nX - 1, nY - 1, nX - 1, nY - 1);   /* behind her */
	return 1;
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
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, SkillAllies) + sizeof(void *))) {
		pEngine->Register("skill.cast", "darkening:Rallying Yell", (void *)&RallyingYell);
		pEngine->Register("skill.cast", "darkening:Warlord's Due", (void *)&WarlordsDue);
	}
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornSkill) + sizeof(void *))) {
		pEngine->Register("worn.effect", "worn:darkening_quickcut", (void *)&QuickCut);
		pEngine->Register("worn.effect", "worn:darkening_cuts", (void *)&ThousandCuts);
	}
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornLeech) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_kiss", (void *)&SuccubusKiss);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, SkillSight) + sizeof(void *)))
		pEngine->Register("skill.cast", "darkening:Fade", (void *)&FadeCast);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornCharges) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_backstab", (void *)&Backstab);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornPoison) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_venomedge", (void *)&VenomEdge);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornSkill) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_headsman", (void *)&Headsman);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, CastAs) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_rout", (void *)&Rout);
	pEngine->Register("worn.effect", "worn:darkening_bastion", (void *)&Bastion);
}
