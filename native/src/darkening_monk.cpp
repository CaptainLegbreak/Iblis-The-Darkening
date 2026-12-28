/* The Monk's designed skills in the build of the classes as Diablo II classes (docs/CLASS_TREES.md, "The Monk's skills").
 *
 * Part of the Darkening's native code: Sustainable Use License (native/LICENSE.md). */
#include <map>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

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

/* Staff Sweep: Hellfire's Monk with a staff strikes those to the right and the left of the one he aims at too (devilution's PM_DoAttack). Here his plain
 * attack's swing does (Iblis-Engine 0624), for 40 percent of what the staff does and 3 more a rank; each is rolled to hit for itself. The stat is the rank */
static int SweepShare(int nRank) { return 37 + 3 * nRank; }
static void StaffSweep(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_SWING || !gpEngine->WornItemType("staf"))
		return;
	const int nShare = SweepShare(p->nEffect), nAt = gpEngine->WornSideBlows(nShare > 100 ? 100 : nShare, 0);
	if (nAt > 0) {
		char szText[80];
		snprintf(szText, sizeof(szText), "Staff Sweep: at %d beside, for %d percent", nAt, nShare > 100 ? 100 : nShare);
		gpEngine->Log(szText);
	}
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

/* Storm Palm: the Storm Demons' way of striking (devilution's M_DoAttack: a second blow 4 Diablo ticks after the first, harder), one enemy struck twice in one
 * motion with his gloves' damage whatever he holds, the first 10 percent harder a rank, the second 100 percent and 15 more a rank and with lightning in it (the
 * skill's row). The second is an unseen missile's, where the enemy stands: it falls on him, or on who is next to where he fell */
static int StormRank(int nRank) { return 10 * (nRank - 1); }
static int StormPalm(const IblisSkillCast *p)
{
	int nType = p->nTargetType, nX = p->nTargetX, nY = p->nTargetY;
	unsigned int nId = p->nTargetId;
	if (nType != IBLIS_UNIT_MONSTER && nType != IBLIS_UNIT_PLAYER) {
		IblisFoundUnit tUnit[1];
		if (gpEngine->SkillFront(nX, nY, 4, 16, tUnit, 1) < 1)
			return 0;
		nType = tUnit[0].nUnitType, nId = tUnit[0].nUnitId, nX = tUnit[0].nX, nY = tUnit[0].nY;
	}
	const int nDamage = gpEngine->SkillPalmHit(nType, nId, StormRank(p->nSkillLevel), 15 + 5 * p->nSkillLevel);
	gpEngine->SkillMissile("d1s_storm_second", nX, nY, nX, nY);
	char szText[80];
	snprintf(szText, sizeof(szText), "Storm Palm: the first blow %d", nDamage);
	gpEngine->Log(szText);
	return 1;
}
static void StormSecond(const IblisMissile *p)
{
	if (!p->bServer || p->nAge < 5 || p->pMemory[0])
		return;
	p->pMemory[0] = 1;
	IblisFoundUnit aUnits[16];
	const int nFound = gpEngine->MissileFindUnits(4, 2, 1, aUnits, 16);
	for (int i = 0; i < nFound; i++) {
		const int nFlags = gpEngine->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		int nLife = 0, nMost = 0;
		if (nFlags < 0 || (nFlags & IBLIS_MONSTER_PLAYERS) || (gpEngine->SkillUnitLife(aUnits[i].nUnitType, aUnits[i].nUnitId, &nLife, &nMost) && nLife <= 0))
			continue;   /* his own side, or falling */
		const int nDamage = gpEngine->SkillPalmHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 100 + 15 * (p->nSkillLevel - 1), 15 + 5 * p->nSkillLevel);
		if (nDamage >= 0) {
			gpEngine->SkillMissile("d1s_storm_strike", aUnits[i].nX, aUnits[i].nY, aUnits[i].nX, aUnits[i].nY);
			gpEngine->SkillHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 100);
		}
		char szText[80];
		snprintf(szText, sizeof(szText), "Storm Palm: the second blow %d", nDamage);
		gpEngine->Log(szText);
		break;
	}
	gpEngine->MissileEnd();
}

/* neither of his own side nor falling already */
static bool Stands(const IblisFoundUnit &t)
{
	const int nFlags = gpEngine->SkillUnitMonster(t.nUnitType, t.nUnitId, 0);
	int nLife = 0, nMost = 0;
	return !(nFlags >= 0 && (nFlags & IBLIS_MONSTER_PLAYERS)) && !(gpEngine->SkillUnitLife(t.nUnitType, t.nUnitId, &nLife, &nMost) && nLife <= 0);
}

/* Acid Touch: one blow with his gloves' damage whatever he holds, 10 percent harder a rank, that poisons for four seconds (the skill's row) and eats 20 percent of its
 * defence and one more a rank meanwhile. One that dies
 * with the acid on it, of this very blow too, bursts into a pool, as the Acid Beasts do as they die (devilution's M2MStartKill: MIS_ACIDPUD; the state's
 * DeathMissile, Iblis-Engine 0622). The pool lies for four seconds and poisons as his palm does who stands in it, but those don't burst for it */
static int AcidTouch(const IblisSkillCast *p)
{
	int nType = p->nTargetType;
	unsigned int nId = p->nTargetId;
	if (nType != IBLIS_UNIT_MONSTER && nType != IBLIS_UNIT_PLAYER) {
		IblisFoundUnit tUnit[1];
		if (gpEngine->SkillFront(p->nTargetX, p->nTargetY, 4, 16, tUnit, 1) < 1)
			return 0;
		nType = tUnit[0].nUnitType, nId = tUnit[0].nUnitId;
	}
	/* on it before the blow, which may kill; a miss puts back what it had */
	const int nHad = gpEngine->SkillStateLeft(nType, nId, "darkening_acid");
	char szText[80];
	snprintf(szText, sizeof(szText), "skill_armor_percent=-%d", 19 + p->nSkillLevel);
	gpEngine->SkillStates(nType, nId, "darkening_acid", 100, szText, 0, 0, 0);
	const int nDamage = gpEngine->SkillPalmHit(nType, nId, 10 * (p->nSkillLevel - 1), 15 + 5 * p->nSkillLevel);
	if (nDamage >= 0)
		gpEngine->SkillHit(nType, nId, 100);
	else
		gpEngine->SkillStateSooner(nType, nId, "darkening_acid", 100 - nHad);
	snprintf(szText, sizeof(szText), "Acid Touch: %d, its defence %d percent", nDamage, gpEngine->SkillUnitStat(nType, nId, "skill_armor_percent"));
	gpEngine->Log(szText);
	return 1;
}
static void AcidPool(const IblisMissile *p)
{
	if (!p->bServer)
		return;
	if (p->bFirst)
		gpEngine->SkillMissile("d1s_acid_splash", p->nX, p->nY, p->nX, p->nY);
	else if (p->nAge % 10)
		return;
	IblisFoundUnit aUnits[32];
	const int nFound = gpEngine->MissileFindUnits(3, 2, 1, aUnits, 32);
	int nIn = 0;
	for (int i = 0; i < nFound; i++) {
		if (!Stands(aUnits[i]))
			continue;
		nIn += gpEngine->SkillHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 100);
	}
	if (p->bFirst || nIn) {
		char szText[80];
		snprintf(szText, sizeof(szText), "Acid Touch: the pool at %d has %d in it", p->nAge, nIn);
		gpEngine->Log(szText);
	}
}

/* Cyclone Palm: a wind about him draws in all within eight sub-tiles, one more every four ranks (the engine's pull, as Void Rift's, a sub-tile a frame; uniques,
 * champions and bosses only slow), and twelve frames on his palm strikes everyone it has brought within six, with his gloves' damage, 30 percent harder and 12
 * more a rank */
static int CyclonePalm(const IblisSkillCast *p)
{
	gpEngine->SkillMissile("d1s_cyclone_half", p->nX, p->nY, p->nX, p->nY);
	return gpEngine->SkillMissile("d1s_cyclone_pull", p->nX, p->nY, p->nX, p->nY);
}
static void CyclonePull(const IblisMissile *p)
{
	IblisFoundUnit aUnits[48];
	if (p->bServer && p->bFirst)
		p->pMemory[1] = gpEngine->MissileFindUnits(6, 2, 1, aUnits, 48);   /* near him before, for the log */
	if (!p->bServer || p->nAge < 12 || p->pMemory[0])
		return;
	p->pMemory[0] = 1;
	const int nFound = gpEngine->MissileFindUnits(6, 2, 1, aUnits, 48);
	int nNear = 0, nHit = 0;
	for (int i = 0; i < nFound; i++) {
		if (!Stands(aUnits[i]))
			continue;
		nNear++;
		nHit += gpEngine->SkillPalmHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 30 + 12 * (p->nSkillLevel - 1), 15 + 5 * p->nSkillLevel) >= 0;
	}
	char szText[80];
	snprintf(szText, sizeof(szText), "Cyclone Palm: %d hit of %d, where %d were near before", nHit, nNear, p->pMemory[1]);
	gpEngine->Log(szText);
}

/* Bursting Palm: one blow with his gloves' damage, 20 percent harder and 10 more a rank, that leaves its mark for five seconds: it bleeds, 40 points and 40
 * more a rank in all (Diablo II's open wounds, half on a unique, a champion or a boss as there), and when it dies, of this very blow too, it bursts (the
 * state's DeathMissile): 40 percent of its most life and 2 more a rank, physical, to every enemy within five sub-tiles */
static int BurstingPalm(const IblisSkillCast *p)
{
	int nType = p->nTargetType;
	unsigned int nId = p->nTargetId;
	if (nType != IBLIS_UNIT_MONSTER && nType != IBLIS_UNIT_PLAYER) {
		IblisFoundUnit tUnit[1];
		if (gpEngine->SkillFront(p->nTargetX, p->nTargetY, 4, 16, tUnit, 1) < 1)
			return 0;
		nType = tUnit[0].nUnitType, nId = tUnit[0].nUnitId;
	}
	/* on it before the blow, which may kill; a miss puts back what it had */
	const int nHad = gpEngine->SkillStateLeft(nType, nId, "darkening_bursting");
	gpEngine->SkillStates(nType, nId, "darkening_bursting", 125, "", 0, 0, 0);
	const int nDamage = gpEngine->SkillPalmHit(nType, nId, 20 + 10 * (p->nSkillLevel - 1), 15 + 5 * p->nSkillLevel);
	char szText[80];
	if (nDamage >= 0) {
		const int nFlags = gpEngine->SkillUnitMonster(nType, nId, 0);
		const int nBleed = 40 * p->nSkillLevel * 256 / 125 / (nFlags < 0 || (nFlags & (IBLIS_MONSTER_UNIQUE | IBLIS_MONSTER_CHAMPION)) ? 2 : 1);
		snprintf(szText, sizeof(szText), "hpregen=-%d", nBleed);
		gpEngine->SkillStates(nType, nId, "openwounds", 125, szText, 0, 0, 0);
	} else
		gpEngine->SkillStateSooner(nType, nId, "darkening_bursting", 125 - nHad);
	snprintf(szText, sizeof(szText), "Bursting Palm: %d", nDamage);
	gpEngine->Log(szText);
	return 1;
}
static void BurstingBlast(const IblisMissile *p)
{
	if (!p->bServer || p->pMemory[0])
		return;
	p->pMemory[0] = 1;
	gpEngine->SkillMissile("d1s_burst_ring", p->nX, p->nY, p->nX, p->nY);
	const int nMost = p->nSize >= (int)sizeof(IblisMissile) ? p->nDeadLife : 0, nBurst = nMost * (40 + 2 * (p->nSkillLevel - 1)) / 100;
	IblisFoundUnit aUnits[48];
	const int nFound = gpEngine->MissileFindUnits(5, 2, 1, aUnits, 48);
	int nHit = 0;
	for (int i = 0; i < nFound && nBurst > 0; i++)
		if (Stands(aUnits[i]))
			nHit += gpEngine->SkillDamage(aUnits[i].nUnitType, aUnits[i].nUnitId, nBurst, "phys");
	char szText[96];
	snprintf(szText, sizeof(szText), "Bursting Palm: bursts for %d of its %d, on %d", nBurst, nMost, nHit);
	gpEngine->Log(szText);
}

/* Epiphany (the design's, after Diablo III's): for 15 seconds and half a one more a rank whoever he strikes with staff or hand he is beside at once, from up to
 * twenty sub-tiles off (the state's DashStrikes, Iblis-Engine 0625), a trail of light along his way; and each swing or palm that lands gives back 4 mana and one
 * more every two ranks, once a swing however many it strikes. Its rest is the skill's own cooldown (skills.txt localdelay). The stat is the rank.
 * pMemory[0]: the frame it last gave mana in */
static int EpiphanyFrames(int nRank) { return (30 + nRank) * 25 / 2; }
static int EpiphanyMana(int nRank) { return 4 + nRank / 2; }
static int EpiphanyCast(const IblisSkillCast *p)
{
	char szText[80];
	snprintf(szText, sizeof(szText), "darkening_epiphany=%d", p->nSkillLevel);
	const int nDone = gpEngine->SkillStates(p->nCasterType, p->nCasterId, "darkening_epiphany", EpiphanyFrames(p->nSkillLevel), szText, NULL, 0, 0);
	snprintf(szText, sizeof(szText), "Epiphany: %d frames", nDone ? EpiphanyFrames(p->nSkillLevel) : 0);
	gpEngine->Log(szText);
	return nDone;
}
static void Epiphany(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_HIT || p->bMissile || p->pMemory[0] == (int)p->nFrame || p->nMana >= p->nMaxMana)
		return;
	p->pMemory[0] = (int)p->nFrame;
	gpEngine->WornHeal(0, EpiphanyMana(p->nEffect) * 256);
	char szText[80];
	snprintf(szText, sizeof(szText), "Epiphany: %d mana on %d", EpiphanyMana(p->nEffect), p->nMana >> 8);
	gpEngine->Log(szText);
}

/* Serenity (the design's, after Diablo III's): for two seconds and a tenth of one more a rank nothing harms him (Iblis-Engine 0626's state_unharmed: no hit takes life or
 * mana, chills, stuns, poisons, staggers or throws him back) and no curse takes (Diablo II's curse_resistance); what is on him already ends, and he heals
 * 10 percent of his life and 1 more a rank. He is free to fight meanwhile. Its rest is the skill's own cooldown (skills.txt localdelay) */
static int SerenityFrames(int nRank) { return (95 + 5 * nRank) / 2; }
static int SerenityHeal(int nRank) { return 9 + nRank; }
static int SerenityCast(const IblisSkillCast *p)
{
	static const char *const kaszHarm[] = { "poison", "cold", "freeze", "stunned", "openwounds", "burning", "slowed", "amplifydamage", "weaken", "dimvision", "taunt",
		"ironmaiden", "terror", "attract", "lifetap", "confuse", "decrepify", "lowerresist", "battlecry", "defense_curse", "blood_mana" };
	int nEnded = 0;
	for (const char *szState : kaszHarm)
		if (gpEngine->SkillStateLeft(p->nCasterType, p->nCasterId, szState) > 0) {
			gpEngine->SkillStateSooner(p->nCasterType, p->nCasterId, szState, 25 * 3600);
			nEnded++;
		}
	const int nDone = gpEngine->SkillStates(p->nCasterType, p->nCasterId, "darkening_serenity", SerenityFrames(p->nSkillLevel), "state_unharmed=1;curse_resistance=100", NULL, 0, 0);
	const int nLife = p->nMaxLife * SerenityHeal(p->nSkillLevel) / 100;
	if (nDone)
		gpEngine->SkillHeal(p->nCasterType, p->nCasterId, nLife, 0);
	char szText[96];
	snprintf(szText, sizeof(szText), "Serenity: %d frames, %d life on %d of %d, %d harms ended", nDone ? SerenityFrames(p->nSkillLevel) : 0, nLife, p->nLife, p->nMaxLife, nEnded);
	gpEngine->Log(szText);
	return nDone;
}

/* Bell of Light (the design's, after Diablo III's Wave of Light): a great bell of light comes down where he points, eight to ten sub-tiles from him, and as it
 * lands, half a second on, its toll strikes every enemy within six sub-tiles with the skill's magic damage and throws it back (the row's ResultFlags) */
#define BELL_LANDS 11
#define BELL_NEAR 8   /* nearer it would hang over him */
#define BELL_FAR 10
static int BellOfLight(const IblisSkillCast *p)
{
	int dx = p->nTargetX - p->nX, dy = p->nTargetY - p->nY;
	if (!dx && !dy)
		dx = dy = 1;
	const double dFar = sqrt((double)(dx * dx + dy * dy)), dWant = dFar < BELL_NEAR ? BELL_NEAR : dFar > BELL_FAR ? BELL_FAR : dFar;
	dx = (int)lround(dx * dWant / dFar), dy = (int)lround(dy * dWant / dFar);
	return gpEngine->SkillMissile("d1s_bell_seed", p->nX, p->nY, p->nX + dx, p->nY + dy);
}
/* what calls it, as Void Rift's seed does (darkening_spells.cpp VoidFly): unseen, it flies to the place, and the bell falls there, or on the last open floor before
 * a wall. pMemory: how near it has come, and the last floor it was over */
static void BellCall(const IblisMissile *p)
{
	if (!p->bServer)
		return;
	const bool bWall = p->pMemory[1] && (p->nX != p->nAimX || p->nY != p->nAimY);
	int nX = bWall ? p->pMemory[1] : p->nX, nY = bWall ? p->pMemory[2] : p->nY;
	/* shut in, it would hang over him: it comes down right behind him, and he is drawn before it */
	if (abs(nX - p->nStartX) < 4 && abs(nY - p->nStartY) < 4)
		nX = p->nStartX - 1, nY = p->nStartY - 1;
	gpEngine->SkillMissile("d1s_bell_fall", nX, nY, nX, nY);
}
static void BellSeed(const IblisMissile *p)
{
	const int nX = p->nAimX - p->nX, nY = p->nAimY - p->nY, nWay = nX * nX + nY * nY;
	if (nWay > 0 && (!p->pMemory[0] || nWay < p->pMemory[0]) && p->nAge < p->nFrames - 2) {
		p->pMemory[0] = nWay + 1;
		p->pMemory[1] = p->nX;
		p->pMemory[2] = p->nY;
		return;
	}
	BellCall(p);
	gpEngine->MissileEnd();
}
static void BellFall(const IblisMissile *p)
{
	if (!p->bServer || p->nAge < BELL_LANDS || p->pMemory[0])
		return;
	p->pMemory[0] = 1;
	gpEngine->SkillMissile("d1s_bell_ring", p->nX, p->nY, p->nX, p->nY);
	gpEngine->SkillMissile("d1s_bell_half", p->nX, p->nY, p->nX, p->nY);
	IblisFoundUnit aUnits[64];
	const int nFound = gpEngine->MissileFindUnits(6, 3, 1, aUnits, 64);
	int nHit = 0;
	for (int i = 0; i < nFound; i++)
		if (Stands(aUnits[i]))
			nHit += gpEngine->SkillHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 100);
	char szText[80];
	snprintf(szText, sizeof(szText), "Bell of Light: %d struck of %d near %d,%d", nHit, nFound, p->nX, p->nY);
	gpEngine->Log(szText);
}

/* Resurrect (Diablo's, SPL_RESURRECT: it brings a dead player back where he fell, with 10 life and no mana): the one who lies nearest where he points, within ten
 * squares of it, stands up there (Iblis-Engine 0628) with a quarter of his life and mana and 3 percent more a rank, what he lost by his body in his hands again,
 * and nothing harms him for two seconds; with no player there, the Monk's own fallen mercenary comes back to him. With no one at all it costs nothing. A column
 * of light comes down behind him, as Diablo's does on him (MIS_RESURRECTBEAM) */
#define RESURRECT_MANA 20   /* mod/excel/skills.d2.txt has it too */
static int ResurrectShare(int nRank) { return 22 + 3 * nRank; }
static int ResurrectCast(const IblisSkillCast *p)
{
	int nType = 0, nX = 0, nY = 0;
	unsigned int nId = 0;
	const int nShare = ResurrectShare(p->nSkillLevel) < 100 ? ResurrectShare(p->nSkillLevel) : 100;
	const int nDone = gpEngine->SkillRaise(p->nTargetX, p->nTargetY, 20, nShare, nShare, &nType, &nId, &nX, &nY);
	if (nDone) {
		gpEngine->SkillStates(nType, nId, "darkening_raised", 50, "state_unharmed=1", NULL, 0, 0);
		gpEngine->SkillMissile("d1s_resurrect_beam", nX - 1, nY - 1, nX - 1, nY - 1);   /* behind him */
	} else {
		gpEngine->SkillHeal(p->nCasterType, p->nCasterId, 0, RESURRECT_MANA);
		gpEngine->UserMessage("DarkeningNoneFallen");
	}
	char szText[96];
	snprintf(szText, sizeof(szText), "Resurrect: %s %u at %d,%d with %d percent", !nDone ? "no one" : nType == IBLIS_UNIT_PLAYER ? "player" : "mercenary", nId, nX, nY, nShare);
	gpEngine->Log(szText);
	return nDone;
}

/* Hidden Paths (as the Secluded Shrine shows a whole level): the map around him, 20 squares and 2
 * more a rank, his own map only. An unseen missile stays where he cast it, and on his client the circle grows with its age, so the map opens outward from him */
#define PATHS_FRAMES 20
static int PathsReach(int nRank) { return 18 + 2 * nRank; }
void RevealAround(unsigned int nOwnerId, int nX, int nY, int nSquares);   // darkening_native.cpp
static int PathsCast(const IblisSkillCast *p)
{
	char szText[64];
	snprintf(szText, sizeof(szText), "Hidden Paths: %d squares around", PathsReach(p->nSkillLevel));
	gpEngine->Log(szText);
	return gpEngine->SkillMissile("d1s_paths_light", p->nX, p->nY, p->nX, p->nY);
}
static void PathsLight(const IblisMissile *p)
{
	if (p->bServer || p->nOwnerType != IBLIS_UNIT_PLAYER)
		return;
	const int nReach = PathsReach(p->nSkillLevel), nNow = nReach * (p->nAge + 1) / PATHS_FRAMES;
	RevealAround(p->nOwnerId, p->nX, p->nY, nNow < nReach ? nNow : nReach);
}

/* Holy Blessing (Diablo's Holy Shrine, which casts Phasing): an aura of his alone. When a blow leaves him below a third of his life, 20 percent of the time and 2
 * more a rank he blinks away, once in eight seconds at most. The blow is still being dealt then, so an unseen cast leaves a burst of light where he stands
 * (Blizzard's cut FamiliarFade) and, a frame on, that missile moves him: seven to nine squares, away from the enemies about him if there is room there. The stat
 * is the rank; pMemory[0]: the frame it may next do so */
static int HolyChance(int nRank) { return 18 + 2 * nRank; }
static void HolyBlessing(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_STRUCK || (int)p->nFrame < p->pMemory[0])
		return;
	const int nLeft = p->nLife - (int)((long long)p->nDamage * p->nPercent / 100);
	if (nLeft <= 0 || nLeft >= p->nMaxLife / 3 || gpEngine->WornRandom(100) >= HolyChance(p->nEffect))
		return;
	if (gpEngine->CastAs("darkening:Holy Step", p->nEffect, 0, 1, 1))
		p->pMemory[0] = (int)p->nFrame + 200;
}
extern "C" int DarkeningNearStairs(int nLevelId, int nX, int nY, int nReach);   // darkening_native.cpp
static std::map<unsigned int, int> &HolyLevels()   /* the level each stepped in: a missile isn't told its own. Kept in a function: this library's globals aren't constructed */
{
	static std::map<unsigned int, int> t;
	return t;
}
static int HolyStepCast(const IblisSkillCast *p)
{
	HolyLevels()[p->nCasterId] = p->nLevelId;
	return gpEngine->SkillMissile("d1s_holy_fade", p->nX, p->nY, p->nX, p->nY);
}
static void HolyFade(const IblisMissile *p)
{
	if (!p->bServer || p->pMemory[0] || p->nAge < 1)
		return;
	p->pMemory[0] = 1;
	int nLife = 0, nMaxLife = 0;
	if (!gpEngine->SkillUnitLife(p->nOwnerType, p->nOwnerId, &nLife, &nMaxLife) || nLife <= 0)
		return;
	IblisFoundUnit aUnits[32];
	const int nFound = gpEngine->MissileFindUnits(16, 2, 1, aUnits, 32);
	double dx = 0, dy = 0;
	for (int i = 0; i < nFound; i++) {   /* the nearer an enemy, the more it counts */
		const double x = p->nX - aUnits[i].nX, y = p->nY - aUnits[i].nY, dNear = x * x + y * y + 1;
		dx += x / dNear;
		dy += y / dNear;
	}
	const double dAway = dx || dy ? atan2(dy, dx) : (p->nSeed % 628) / 100.0;
	int nTries = 0, nDone = 0;
	for (; nTries < 24 && !nDone; nTries++) {   /* straight away, then ever further to either side */
		const double dTurn = dAway + (nTries % 8 + 1) / 2 * 0.785 * (nTries & 1 ? 1 : -1);
		const int nFar = 18 - 2 * (nTries / 8);
		nDone = gpEngine->SkillMove(p->nX + (int)lround(cos(dTurn) * nFar), p->nY + (int)lround(sin(dTurn) * nFar));
		/* the free spot nearest a point inside the rock may be right beside where he was, which is no way out, or beside the stairs, which would take him */
		IblisFoundUnit aWhere[16];
		const int nWhere = nDone ? gpEngine->MissileFindUnits(40, 1, 0, aWhere, 16) : 0;
		for (int i = 0; i < nWhere; i++)
			if (aWhere[i].nUnitType == p->nOwnerType && aWhere[i].nUnitId == p->nOwnerId
			    && ((abs(aWhere[i].nX - p->nX) < 8 && abs(aWhere[i].nY - p->nY) < 8) || DarkeningNearStairs(HolyLevels()[p->nOwnerId], aWhere[i].nX, aWhere[i].nY, 5)))
				nDone = 0;
	}
	if (nDone)
		gpEngine->SkillState(p->nOwnerType, p->nOwnerId, "darkening_holystep", 12, NULL, 0);
	char szText[96];
	snprintf(szText, sizeof(szText), "Holy Blessing: blinks at %d of %d life, %d enemies near, tries %d, done %d", nLife, nMaxLife, nFound, nTries, nDone);
	gpEngine->Log(szText);
}

/* Cryptic Blessing (Diablo's Cryptic Shrine, which casts Nova): an aura of his alone. Every third second a ring of lightning goes out from him, for two thirds of what
 * the Sorcerer's Nova does (the row's damage, tools/spell_pack.py CRYPTIC); while no enemy is within its reach it waits, and comes in the second one is (an
 * unseen cast looks for one, as a worn.effect behaviour can't). The stat is the rank */
#define CRYPTIC_REACH 11   /* sub-tiles: as far as the ring goes, near enough */
static std::map<unsigned int, int> &CrypticWaits()   /* the seconds until his next; kept in a function, as HolyLevels */
{
	static std::map<unsigned int, int> t;
	return t;
}
static void CrypticBlessing(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_SECOND)
		return;
	int &nWait = CrypticWaits()[p->nPlayerId];
	if (nWait > 0 && --nWait > 0)
		return;
	gpEngine->CastAs("darkening:Cryptic Seek", p->nEffect, 0, 1, 1);
}
static int CrypticSeekCast(const IblisSkillCast *p)
{
	int nType = 0, nX = 0, nY = 0;
	unsigned int nId = 0;
	if (!gpEngine->SkillNextEnemy(p->nX, p->nY, CRYPTIC_REACH, p->nCasterId, &nType, &nId, &nX, &nY))   /* as Chain Lightning picks one: no friend, no townsman */
		return 0;
	const int nDone = gpEngine->CastAs("darkening:Cryptic Nova", p->nSkillLevel, 0, p->nX, p->nY);
	if (nDone)
		CrypticWaits()[p->nCasterId] = 3;
	char szText[80];
	snprintf(szText, sizeof(szText), "Cryptic Blessing: an enemy at %d,%d from him, a nova at %d, done %d", nX - p->nX, nY - p->nY, p->nSkillLevel, nDone);
	gpEngine->Log(szText);
	return nDone;
}

/* Spooky Blessing (Diablo's Spooky Shrine, which heals every player but the one who touches it): an aura of his that never heals him. Every second second each of
 * his party, their mercenaries and pets that an aura of his would reach (Iblis-Engine 0632) gets back a fiftieth of its life at the first rank and more a rank,
 * 7 percent at 20. The stat is the rank */
static int SpookyTenSeconds(int nRank) { return 10 + (nRank - 1) * 25 / 19; }   /* percent of its life in ten seconds: the row's text has it too */
static int SpookyReach(int nRank) { return 14 + 2 * nRank; }   /* as its sisters': their row's ln12 */
static std::map<unsigned int, bool> &SpookyOdd()   /* whether the last second was one of rest; kept in a function, as HolyLevels */
{
	static std::map<unsigned int, bool> t;
	return t;
}
static void SpookyBlessing(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_SECOND)
		return;
	bool &bOdd = SpookyOdd()[p->nPlayerId];
	bOdd = !bOdd;
	if (bOdd)
		gpEngine->CastAs("darkening:Spooky Mend", p->nEffect, 0, 1, 1);
}
static int SpookyMendCast(const IblisSkillCast *p)
{
	IblisFoundUnit aUnits[32];
	const int nFound = gpEngine->SkillAllies(SpookyReach(p->nSkillLevel), aUnits, 32);
	int nHealed = 0, nMost = 0;
	for (int i = 0; i < nFound; i++) {
		int nLife = 0, nMaxLife = 0;
		if (!gpEngine->SkillUnitLife(aUnits[i].nUnitType, aUnits[i].nUnitId, &nLife, &nMaxLife) || nLife <= 0 || nLife >= nMaxLife)
			continue;
		const int nHeal = (nMaxLife * SpookyTenSeconds(p->nSkillLevel) + 499) / 500;
		gpEngine->SkillHeal(aUnits[i].nUnitType, aUnits[i].nUnitId, nHeal, 0);
		gpEngine->SkillState(aUnits[i].nUnitType, aUnits[i].nUnitId, "darkening_spookmend", 52, NULL, 0);   /* the green wisps, until the next */
		nHealed++;
		nMost = nHeal > nMost ? nHeal : nMost;
	}
	if (nHealed) {
		char szText[96];
		snprintf(szText, sizeof(szText), "Spooky Blessing: %d of %d near him healed, %d at most", nHealed, nFound, nMost);
		gpEngine->Log(szText);
	}
	return nHealed;
}

/* Murphy's Curse (Hellfire's Murphy's Shrine, which breaks an item or takes gold one time in three): an aura that turns his enemies' luck. Every second each enemy
 * within its reach is cursed for a little longer than the next: 5 in 100 of its blows that would have landed miss, one more a rank, and it drops 25 percent more
 * gold if it dies so, 5 more a rank (Iblis-Engine 0633). And it may stumble, held for half a second: 5 times in a hundred a second and one more every two ranks;
 * no unique one does. The stat is the rank; the enemies are those the cast's own row's aurafilter, Conviction's, lets through */
static int MurphyReach(int nRank) { return 11 + nRank; }   /* the row's ln12 */
static int MurphyMisses(int nRank) { return 4 + nRank; }
static int MurphyGold(int nRank) { return 20 + 5 * nRank; }
static int MurphyStumbles(int nRank) { return 5 + nRank / 2; }
static void MurphysCurse(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_SECOND)
		gpEngine->CastAs("darkening:Murphy's Luck", p->nEffect, 0, 1, 1);
}
static int MurphysLuckCast(const IblisSkillCast *p)
{
	IblisFoundUnit aUnits[64];
	const int nFound = gpEngine->SkillAllies(MurphyReach(p->nSkillLevel), aUnits, 64);   /* by this row's filter: his enemies */
	char szStats[80];
	snprintf(szStats, sizeof(szStats), "state_misses_percent=%d;state_gold_percent=%d", MurphyMisses(p->nSkillLevel), MurphyGold(p->nSkillLevel));
	int nStumble = 0;
	for (int i = 0; i < nFound; i++) {
		gpEngine->SkillStates(aUnits[i].nUnitType, aUnits[i].nUnitId, "darkening_murphied", 35, szStats, NULL, 0, 0);
		const int nFlags = gpEngine->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		if (nFlags >= 0 && !(nFlags & IBLIS_MONSTER_UNIQUE) && gpEngine->SkillRandom(100) < MurphyStumbles(p->nSkillLevel))
			nStumble += gpEngine->SkillState(aUnits[i].nUnitType, aUnits[i].nUnitId, "stunned", 13, NULL, 0) != 0;
	}
	if (nStumble) {
		char szText[80];
		snprintf(szText, sizeof(szText), "Murphy's Curse: %d cursed, %d of them stumble", nFound, nStumble);
		gpEngine->Log(szText);
	}
	return nFound;
}

/* called from IblisModInit */
void RegisterMonk(const IblisEngine *pEngine)
{
	gpEngine = pEngine;
	if (!Strength().bOn || pEngine->nSize < (int)(offsetof(IblisEngine, WornWears) + sizeof(void *)))
		return;
	pEngine->Register("worn.effect", "worn:darkening_openhand", (void *)&OpenHand);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornSideBlows) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_staffsweep", (void *)&StaffSweep);
	pEngine->Register("skill.cast", "darkening:Epiphany", (void *)&EpiphanyCast);
	pEngine->Register("skill.cast", "darkening:Serenity", (void *)&SerenityCast);
	pEngine->Register("skill.cast", "darkening:Bell of Light", (void *)&BellOfLight);
	pEngine->Register("missile.move", "d1s_bell_fall", (void *)&BellFall);
	pEngine->Register("missile.move", "d1s_bell_seed", (void *)&BellSeed);
	pEngine->Register("missile.stop", "d1s_bell_seed", (void *)&BellCall);   /* at a wall */
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, SkillAllies) + sizeof(void *))) {
		pEngine->Register("worn.effect", "worn:darkening_spooky", (void *)&SpookyBlessing);
		pEngine->Register("skill.cast", "darkening:Spooky Mend", (void *)&SpookyMendCast);
		pEngine->Register("worn.effect", "worn:darkening_murphy", (void *)&MurphysCurse);
		pEngine->Register("skill.cast", "darkening:Murphy's Luck", (void *)&MurphysLuckCast);
	}
	pEngine->Register("worn.effect", "worn:darkening_cryptic", (void *)&CrypticBlessing);
	pEngine->Register("skill.cast", "darkening:Cryptic Seek", (void *)&CrypticSeekCast);
	pEngine->Register("worn.effect", "worn:darkening_holy", (void *)&HolyBlessing);
	pEngine->Register("skill.cast", "darkening:Holy Step", (void *)&HolyStepCast);
	pEngine->Register("missile.move", "d1s_holy_fade", (void *)&HolyFade);
	pEngine->Register("skill.cast", "darkening:Hidden Paths", (void *)&PathsCast);
	pEngine->Register("missile.move", "d1s_paths_light", (void *)&PathsLight);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, SkillRaise) + sizeof(void *)))
		pEngine->Register("skill.cast", "darkening:Resurrect", (void *)&ResurrectCast);
	pEngine->Register("worn.effect", "worn:darkening_epiphany", (void *)&Epiphany);
	pEngine->Register("skill.cast", "darkening:Sweeping Palm", (void *)&SweepingPalm);
	pEngine->Register("skill.cast", "darkening:Storm Palm", (void *)&StormPalm);
	pEngine->Register("missile.move", "d1s_storm_second", (void *)&StormSecond);
	pEngine->Register("skill.cast", "darkening:Acid Touch", (void *)&AcidTouch);
	pEngine->Register("missile.move", "d1s_acid_pool", (void *)&AcidPool);
	pEngine->Register("skill.cast", "darkening:Cyclone Palm", (void *)&CyclonePalm);
	pEngine->Register("missile.move", "d1s_cyclone_pull", (void *)&CyclonePull);
	pEngine->Register("skill.cast", "darkening:Bursting Palm", (void *)&BurstingPalm);
	pEngine->Register("missile.move", "d1s_burst_blast", (void *)&BurstingBlast);
}
