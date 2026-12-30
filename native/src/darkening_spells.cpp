/* The Darkening's spells that run as native skill.cast behaviours (Iblis-Engine docs/MODDING.md, "Skills in native
 * code"; framework step D7). Each is registered under its skills.txt row's name and runs on the server when the cast
 * lands, as Diablo's own Add... function does it (Devilution's missiles.cpp: AddHeal, AddHealOther, AddTeleport,
 * AddRndTeleport, Hellfire's versions), through the engine's Skill commands.
 *
 * Diablo's squares are 2x2 of Diablo II's sub-tiles; its random draws become draws from the caster's seed.
 */
#include <tuple>
#include <set>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <stdlib.h>
#include <vector>
#include <string>
#include <mutex>
#include <map>
#include "IblisModApi.h"
#include "strength.h"
#include <cstdio>

/* darkening_uniques.cpp */
bool DarkeningWearsUnique(const char *szIndex);
bool DarkeningCasterHasPenance();
bool DarkeningCasterHasMantle();
bool DarkeningStarIsBloodmail();

int DarkeningMonsterNoBerserk(const char *szClass);   /* darkening_native.cpp (Berserk) */

namespace {

const IblisEngine *gpSpells;

/* the first casts of a game in ModLog.txt (-modlog), to see each spell run */
void Note(const IblisSkillCast *pCast, const char *szWhat, int nValue, int nDone)
{
	static int nNotes;
	if (nNotes++ >= 80)
		return;
	char szLine[200];
	snprintf(szLine, sizeof(szLine), "%s (level %d, by %s at %d,%d, str %d dex %d vit %d life %d/%d): %s %d%s", pCast->szSkill,
	    pCast->nSkillLevel, pCast->szCasterClass, pCast->nX, pCast->nY, pCast->nStrength, pCast->nDexterity, pCast->nVitality,
	    pCast->nLife, pCast->nMaxLife, szWhat, nValue, nDone ? "" : " (not done)");
	gpSpells->Log(szLine);
}

/* Diablo's heal: 1-10, then 1-4 a character level and 1-6 a spell level; warriors and monks twice that, rogues
 * half again (AddHeal, Hellfire). */
int HealAmount(const IblisSkillCast *pCast)
{
	int nHeal = gpSpells->SkillRandom(10) + 1;
	for (int i = 0; i < pCast->nCharLevel; i++)
		nHeal += gpSpells->SkillRandom(4) + 1;
	for (int i = 0; i < pCast->nSkillLevel; i++)
		nHeal += gpSpells->SkillRandom(6) + 1;
	const char *c = pCast->szCasterClass ? pCast->szCasterClass : "";
	if ((c[0] == 'd' && c[1] == 'w' && c[2] == 'r') || (c[0] == 'd' && c[1] == 'm' && c[2] == 'k'))
		nHeal *= 2;
	else if (c[0] == 'd' && c[1] == 'r' && c[2] == 'g')
		nHeal += nHeal / 2;
	return nHeal;
}

int Healing(const IblisSkillCast *pCast)
{
	const int nHeal = HealAmount(pCast);
	const int nDone = gpSpells->SkillHeal(pCast->nCasterType, pCast->nCasterId, nHeal, 0);
	Note(pCast, "heals the caster by", nHeal, nDone);
	return nDone;
}

/* Mana (Hellfire's, AddMana): 1-10, then 1-4 a character level and 1-6 a spell level, times the class's splRestoreMana
 * (the Sorcerer and the Monk twice, the Rogue half again); the Magi (AddMagi): all of it */
int ManaSpell(const IblisSkillCast *pCast)
{
	int nMana = gpSpells->SkillRandom(10) + 1;
	for (int i = 0; i < pCast->nCharLevel; i++)
		nMana += gpSpells->SkillRandom(4) + 1;
	for (int i = 0; i < pCast->nSkillLevel; i++)
		nMana += gpSpells->SkillRandom(6) + 1;
	const char *c = pCast->szCasterClass ? pCast->szCasterClass : "";
	if ((c[0] == 'd' && c[1] == 's' && c[2] == 'r') || (c[0] == 'd' && c[1] == 'm' && c[2] == 'k'))
		nMana *= 2;
	else if (c[0] == 'd' && c[1] == 'r' && c[2] == 'g')
		nMana += nMana / 2;
	const int nDone = gpSpells->SkillHeal(pCast->nCasterType, pCast->nCasterId, 0, nMana);
	Note(pCast, "gives the caster mana", nMana, nDone);
	return nDone;
}

int Magi(const IblisSkillCast *pCast)
{
	const int nDone = gpSpells->SkillHeal(pCast->nCasterType, pCast->nCasterId, 0, pCast->nMaxMana > 0 ? pCast->nMaxMana : 1);
	Note(pCast, "fills the caster's mana", pCast->nMaxMana, nDone);
	return nDone;
}

/* Warp (Hellfire's AddWarp): to the stairs nearest the caster, beside them (darkening_native.cpp keeps each level's) */
extern "C" int DarkeningWarpTarget(int nLevelId, int nX, int nY, int *pnX, int *pnY);
int Warp(const IblisSkillCast *pCast)
{
	int nX, nY;
	int nDone = DarkeningWarpTarget(pCast->nLevelId, pCast->nX, pCast->nY, &nX, &nY);
	/* already there: stay (a move onto his own spot would set him on the nearest free one, perhaps the stairs) */
	if (nDone && (abs(nX - pCast->nX) > 1 || abs(nY - pCast->nY) > 1))
		nDone = gpSpells->SkillMove(nX, nY);
	Note(pCast, "warps the caster to the nearest stairs", 0, nDone);
	return nDone;
}

/* Town Portal (AddTown): a portal to town where the caster stands, as the scroll's; the engine's (0327) refuses it in
 * town, as Diablo's spell can't be cast there */
int TownPortal(const IblisSkillCast *pCast)
{
	const int nDone = gpSpells->SkillTownPortal ? gpSpells->SkillTownPortal() : 0;
	Note(pCast, "opens a town portal", 0, nDone);
	return nDone;
}

/* Heal Other: the same amount on the player cast at (Diablo heals the player under the cursor) */
int HealOther(const IblisSkillCast *pCast)
{
	if (pCast->nTargetType != IBLIS_UNIT_PLAYER || pCast->nTargetId == pCast->nCasterId)
		return 0;
	const int nHeal = HealAmount(pCast);
	const int nDone = gpSpells->SkillHeal(pCast->nTargetType, pCast->nTargetId, nHeal, 0);
	Note(pCast, "heals the player cast at by", nHeal, nDone);
	return nDone;
}

/* Teleport: to the square cast at, or the nearest free one (AddTeleport's crawl; the engine finds the free spot) */
int Teleport(const IblisSkillCast *pCast)
{
	const int nDone = gpSpells->SkillMove(pCast->nTargetX, pCast->nTargetY);
	Note(pCast, "to the point cast at, x", pCast->nTargetX, nDone);
	return nDone;
}

/* Phasing: 4 to 6 squares away on each axis, either way (AddRndTeleport), tried until a spot takes the caster */
int Phasing(const IblisSkillCast *pCast)
{
	for (int nTries = 0; nTries < 20; nTries++) {
		int dx = gpSpells->SkillRandom(3) + 4, dy = gpSpells->SkillRandom(3) + 4;
		if (gpSpells->SkillRandom(2))
			dx = -dx;
		if (gpSpells->SkillRandom(2))
			dy = -dy;
		if (gpSpells->SkillMove(pCast->nX + 2 * dx, pCast->nY + 2 * dy)) {
			Note(pCast, "moves the caster, tries", nTries + 1, 1);
			return 1;
		}
	}
	Note(pCast, "found no spot, tries", 20, 0);
	return 0;
}

/* Stone Curse: the monster cast at turns to stone for (spell level + 6) x 16 ticks, at most 240 (AddStone): held in
 * place, still to be hit. Diablo II's stunned state holds it. (Diablo never stones Diablo himself: that check comes
 * with him, D8.) */
int StoneCurse(const IblisSkillCast *pCast)
{
	if (pCast->nTargetType != IBLIS_UNIT_MONSTER)
		return 0;
	int nTicks = pCast->nSkillLevel + 6;
	if (nTicks > 15)
		nTicks = 15;
	nTicks <<= 4;
	const int nDone = gpSpells->SkillState(pCast->nTargetType, pCast->nTargetId, "stunned", nTicks * 25 / 20, 0, 0);
	Note(pCast, "stones the monster cast at, frames", nTicks * 25 / 20, nDone);
	return nDone;
}

/* Blood Boil (Hellfire's, the book's) and Rage (the warrior's, the same spell): +2 strength, +1.5 dexterity and +2
 * vitality a character level for (character level + 10 a spell level + 245) ticks, then the same the other way for
 * as long, then 6 life a character level lost, never below 1 (AddBlodboil, MI_Blodboil, CalcPlrItemVals). Not while
 * one runs, nor with no more life than the character level. */
int BloodBoil(const IblisSkillCast *pCast)
{
	if (pCast->nCasterType != IBLIS_UNIT_PLAYER || pCast->nLife <= pCast->nCharLevel) {
		Note(pCast, "refused: no more life than the character level, life", pCast->nLife, 0);
		return 0;
	}
	const int l = pCast->nCharLevel;
	char szStats[128];
	/* the Warrior's Arms skills ask the stat, which 1.0 hasn't */
	const char *szRaging = Strength().bOn ? ";darkening_raging=1" : "";
	snprintf(szStats, sizeof(szStats), "strength=%d;dexterity=%d;vitality=%d%s", 2 * l, l + l / 2, 2 * l, szRaging);
	/* Penance, a unique of the classes as Diablo II classes (darkening_uniques.cpp): the rage has no end and no weariness after
	 * it, and drains an eighth of a life a second for each character level until it is cast again */
	const int nLeft = gpSpells->SkillStateLeft ? gpSpells->SkillStateLeft(pCast->nCasterType, pCast->nCasterId, "darkening_bloodboil") : 0;
	if (nLeft > 25 * 60 * 60) {
		const int nEnded = gpSpells->SkillStates(pCast->nCasterType, pCast->nCasterId, "darkening_bloodboil", 1, "", NULL, 0, 0);
		Note(pCast, "ends the rage without end, frames left", nLeft, nEnded);
		return nEnded;
	}
	if (DarkeningCasterHasPenance()) {
		snprintf(szStats, sizeof(szStats), "strength=%d;dexterity=%d;vitality=%d;hpregen=%d%s", 2 * l, l + l / 2, 2 * l, -(l * 256 / 200 + 1), szRaging);
		const int nBegun = gpSpells->SkillStates(pCast->nCasterType, pCast->nCasterId, "darkening_bloodboil", 25 * 60 * 60 * 24, szStats, NULL, 0, 0);
		Note(pCast, "rages without end, life drained a frame in 256ths", l * 256 / 200 + 1, nBegun);
		return nBegun;
	}
	const int nFrames = (l + 10 * pCast->nSkillLevel + 245) * 25 / 20;
	const int nDone = gpSpells->SkillStates(pCast->nCasterType, pCast->nCasterId, "darkening_bloodboil", nFrames, szStats,
	    "darkening_fatigue", nFrames, 6 * l);
	Note(pCast, "boils the caster's blood, frames", nFrames, nDone);
	return nDone;
}

/* Berserk (Hellfire's AddBerserk): the monster cast at turns on whatever is near, for good, its damage raised by 20 to
 * 29 percent (plus the spell level, which Diablo II's percent stat can't add). Diablo II's Confuse state makes a
 * monster attack the units near it, monsters and players; it keeps it until it dies. As Hellfire, it passes over a
 * unique monster, Diablo, a player's golem, one already berserk, the magic-immune, and the magic-resistant one time in
 * two (Iblis-Engine 0393's SkillUnitMonster and SkillUnitStat; Diablo's resistant is 75 and immune 100 here); the
 * spell is spent either way. Different: Hellfire takes the nearest such monster within 5 squares of the point cast
 * at; here only the monster cast at. */
int Berserk(const IblisSkillCast *pCast)
{
	if (pCast->nTargetType != IBLIS_UNIT_MONSTER)
		return 0;
	if (gpSpells->nSize >= (int)(offsetof(IblisEngine, SkillUnitMonster) + sizeof(void *)) && gpSpells->SkillUnitMonster) {
		const char *szClass = NULL;
		const int nFlags = gpSpells->SkillUnitMonster(pCast->nTargetType, pCast->nTargetId, &szClass);
		const int nMagic = gpSpells->SkillUnitStat(pCast->nTargetType, pCast->nTargetId, "magicresist");
		const char *szWhy = nFlags < 0 ? "not a monster"
		    : (nFlags & (IBLIS_MONSTER_UNIQUE | IBLIS_MONSTER_PLAYERS)) || DarkeningMonsterNoBerserk(szClass) ? "a unique, Diablo or a golem"
		    : gpSpells->SkillStateLeft(pCast->nTargetType, pCast->nTargetId, "confuse") > 0 ? "already berserk"
		    : nMagic >= 100 ? "immune to magic"
		    : nMagic >= 75 && gpSpells->SkillRandom(2) != 0 ? "resists magic"
		    : NULL;
		if (szWhy) {
			char szLine[160];
			snprintf(szLine, sizeof(szLine), "Berserk passes over %s: %s", szClass ? szClass : "the target", szWhy);
			gpSpells->Log(szLine);
			return 1;
		}
	}
	const int nPercent = 20 + gpSpells->SkillRandom(10);
	const int nDone = gpSpells->SkillState(pCast->nTargetType, pCast->nTargetId, "confuse", 25 * 60 * 60 * 24, "damagepercent", nPercent);
	Note(pCast, "drives the monster berserk, damage percent", nPercent, nDone);
	return nDone;
}

/* Reflect (Hellfire's AddReflection): spell level x character level more blows turned (level 0 counts as 2), kept with
 * the character in item_d1reflect (Iblis-Engine 0379's SkillAddStat); each monster blow on him spends one (ReflectBlow) */
int Reflect(const IblisSkillCast *pCast)
{
	if (pCast->nCasterType != IBLIS_UNIT_PLAYER || gpSpells->nSize < (int)(offsetof(IblisEngine, SkillAddStat) + sizeof(void *))
	    || !gpSpells->SkillAddStat)
		return 0;
	const int nAdd = (pCast->nSkillLevel ? pCast->nSkillLevel : 2) * pCast->nCharLevel;
	const int nNow = gpSpells->SkillAddStat(pCast->nCasterType, pCast->nCasterId, "item_d1reflect", nAdd);
	if (nNow > 0xFFFF)
		gpSpells->SkillAddStat(pCast->nCasterType, pCast->nCasterId, "item_d1reflect", 0xFFFF - nNow);
	Note(pCast, "reflects more blows, now", nNow, nNow >= 0);
	return nNow >= 0;
}

/* Infravision (AddInfra, MI_Infra): 1584 ticks, an eighth more for each spell level, as the "infravision" state, by
 * which Iblis-Engine 0380 draws dark monsters red at full light. (Diablo adds its items' spell duration too, which no
 * Diablo item has.) */
int Infravision(const IblisSkillCast *pCast)
{
	int nTicks = 1584;
	for (int i = pCast->nSkillLevel; i > 0; i--)
		nTicks += nTicks >> 3;
	const int nFrames = nTicks * 25 / 20;
	const int nDone = gpSpells->SkillState(pCast->nCasterType, pCast->nCasterId, "infravision", nFrames, "", 0);
	Note(pCast, "sees in the dark, frames", nFrames, nDone);
	return nDone;
}

/* the Golem (Hellfire's SpawnGolem): life 2 x (320 x spell level + a third of the caster's mana) in 64ths, armour 25,
 * to-hit 5 x (spell level + 8) + 2 x character level, damage 2 x (spell level + 4) to 2 x (spell level + 8), on the
 * pet Diablo II's clay golem summoning makes (Iblis-Engine 0379's skill.summon) */
int GolemStats(IblisSummon *pSummon)
{
	const int sl = pSummon->nSkillLevel;
	pSummon->nLife = (2 * (320 * sl + (pSummon->nMaxMana * 64) / 3)) >> 6;
	pSummon->nArmorClass = 25;
	pSummon->nToHit = 5 * (sl + 8) + 2 * pSummon->nCharLevel;
	pSummon->nMinDamage = 2 * (sl + 4);
	pSummon->nMaxDamage = 2 * (sl + 8);
	return 1;
}

/* ---- missiles (missile.move: every frame, on the server and on each client, from what both share) ---- */

/* Diablo's eight directions in its squares (and so in Diablo II's sub-tiles): S, SW, W, NW, N, NE, E, SE */
const int kDirX[8] = { 1, 0, -1, -1, -1, 0, 1, 1 };
const int kDirY[8] = { 1, 1, 1, 0, -1, -1, -1, 0 };

int Direction8(int dx, int dy)
{
	int nBest = 0;
	long long nBestDot = -(1LL << 62);
	for (int d = 0; d < 8; d++) {
		/* the diagonals are longer: compare on the unit circle (x 1000, rounded) */
		const int nLen = (kDirX[d] && kDirY[d]) ? 707 : 1000;
		const long long nDot = ((long long)dx * kDirX[d] + (long long)dy * kDirY[d]) * nLen;
		if (nDot > nBestDot) {
			nBestDot = nDot;
			nBest = d;
		}
	}
	return nBest;
}

/* Charged Bolt's sparks (MI_Cbolt): every 16 + 1 ticks a spark turns to its cast direction plus the next step of a
 * fixed table, starting at a random step (AddCbolt: 1 to 15); so each spark zigzags its own way about the line cast
 * along. Memory: 0 the cast direction, 1 the table step, 2 frames to the next turn. */
void ChargedBoltSpark(const IblisMissile *pMissile)
{
	static const int kPath[16] = { -1, 0, 1, -1, 0, 1, -1, -1, 0, 0, 1, 1, 0, 1, -1, 0 };
	int *m = pMissile->pMemory;
	if (pMissile->bFirst) {
		m[0] = Direction8(pMissile->nAimX - pMissile->nStartX, pMissile->nAimY - pMissile->nStartY);
		m[1] = (int)(pMissile->nSeed % 15) + 1;
		m[2] = 0;
	}
	if (m[2] > 0) {
		m[2]--;
		return;
	}
	const int d = (m[0] + kPath[m[1]]) & 7;
	m[1] = (m[1] + 1) & 15;
	m[2] = 17 * 25 / 20;   /* 17 ticks, in frames */
	gpSpells->MissileTurn(pMissile->nX + 64 * kDirX[d], pMissile->nY + 64 * kDirY[d]);
}

/* Diablo's lightning (MI_Lightctrl): the bolt leaves a segment (AddLightning) on each square it comes into after
 * the first, where it lingers and flickers; a Diablo square is two sub-tiles. Only drawn: the client makes them,
 * the bolt itself does the hits on the server. Memory 0, 1: where the last segment was left. */
void LightningBolt(const IblisMissile *pMissile)
{
	int *m = pMissile->pMemory;
	if (pMissile->bFirst) {
		m[0] = pMissile->nStartX;
		m[1] = pMissile->nStartY;
	}
	if (pMissile->bServer)
		return;
	const int dx = pMissile->nX - m[0], dy = pMissile->nY - m[1];
	if (dx > -2 && dx < 2 && dy > -2 && dy < 2)
		return;
	m[0] = pMissile->nX;
	m[1] = pMissile->nY;
	gpSpells->MissileSpawn("d1s_lightning_segment", pMissile->nX, pMissile->nY, pMissile->nX, pMissile->nY);
}

/* a flame of Diablo's Flame Wave (MI_Firemove: CheckMissileCol every tick): on the server, every frame, each monster on
 * its square takes the skill's damage, Diablo's a tick in a frame's share (SpellDamage), rolled within Diablo's range
 * each frame where Diablo rolls once a flame */
void FlameWaveFlame(const IblisMissile *pMissile)
{
	if (!pMissile->bServer)
		return;
	IblisFoundUnit aUnits[16];
	const int nFound = gpSpells->MissileFindUnits(2, 2, 1, aUnits, 16);
	for (int i = 0; i < nFound; i++)   /* on the flame's own square: two sub-tiles each way */
		if (aUnits[i].nX >> 1 == pMissile->nX >> 1 && aUnits[i].nY >> 1 == pMissile->nY >> 1)
			gpSpells->SkillHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 100);
}

/* Diablo's Flame Wave (AddWave, MI_Wave): flames on the square ahead of the caster in the cast's direction (of eight)
 * and, from it, (spell level / 2 + 2) more on each side across that direction, each rolling on in the cast direction
 * (the row d1s_flamewave_flame: Diablo's speed and range); a Diablo square is two sub-tiles. Diablo stops a side at
 * its first wall; here a flame laid in a wall ends there. */
int FlameWaveCast(const IblisSkillCast *p)
{
	const int d = Direction8(p->nTargetX - p->nX, p->nTargetY - p->nY);
	const int da = (d + 6) & 7, db = (d + 2) & 7;
	const int nFar = 60;   /* a heading only: Diablo II makes no missile aimed 100 sub-tiles or more away */
	const int x0 = p->nX + 2 * kDirX[d], y0 = p->nY + 2 * kDirY[d];
	int nDone = gpSpells->SkillMissile("d1s_flamewave_flame", x0, y0, x0 + nFar * kDirX[d], y0 + nFar * kDirY[d]);
	const int nSide = (p->nSkillLevel >> 1) + 2;
	for (int j = 1; j <= nSide; j++) {
		const int xa = x0 + 2 * j * kDirX[da], ya = y0 + 2 * j * kDirY[da];
		const int xb = x0 + 2 * j * kDirX[db], yb = y0 + 2 * j * kDirY[db];
		nDone += gpSpells->SkillMissile("d1s_flamewave_flame", xa, ya, xa + nFar * kDirX[d], ya + nFar * kDirY[d]);
		nDone += gpSpells->SkillMissile("d1s_flamewave_flame", xb, yb, xb + nFar * kDirX[d], yb + nFar * kDirY[d]);
	}
	Note(p, "flame wave, flames", nDone, nDone > 0);
	return nDone > 0;
}

/* Diablo's Inferno (AddFlamec, MI_Flamec): a jet that leaves a flame on each of the first three squares it enters on
 * its way to the point cast at, the k-th (from 0) burning 5 k + 20 ticks (rows d1s_inferno_flame0 to 2) */
int InfernoCast(const IblisSkillCast *p)
{
	double dx = p->nTargetX - p->nX, dy = p->nTargetY - p->nY;
	double fLen = dx * dx + dy * dy;
	if (fLen < 1.0) {
		dx = kDirX[0];
		dy = kDirY[0];
		fLen = 2.0;
	}
	fLen = sqrt(fLen);
	int nDone = 0;
	for (int k = 0; k < 3; k++) {
		const int x = p->nX + (int)floor(2.0 * (k + 1) * dx / fLen + 0.5);
		const int y = p->nY + (int)floor(2.0 * (k + 1) * dy / fLen + 0.5);
		char szRow[32];
		snprintf(szRow, sizeof(szRow), "d1s_inferno_flame%d", k);
		nDone += gpSpells->SkillMissile(szRow, x, y, x, y);
	}
	Note(p, "inferno, flames", nDone, nDone > 0);
	return nDone > 0;
}

/* Hellfire's runes: the cast lays the rune at the point (missiles_*_rune; not Diablo's search for a free square near
 * it), a still missile that both sides keep (sent to the clients) */
/* Hellfire's runes ask their item's Magic (misc.darkening.txt d1ReqMag; shown on the rune, RuneRequirement): below
 * it the rune isn't laid and stays (a native result of 0 uses no scroll up) */
int LayRune(const IblisSkillCast *pCast, const char *szRune, int nMagic = 0)
{
	/* with the classes as Diablo II classes the rune items cast "Scroll of" copies, and the Rogue's own rune skills ask no Magic */
	const char *szName = strchr(pCast->szSkill, ':');
	if (nMagic && szName && strncmp(szName + 1, "scroll of ", 10)
	    && gpSpells->SkillIdByName((std::string("darkening:Scroll of ") + (szName + 1)).c_str()) >= 0)
		nMagic = 0;
	if (pCast->nCasterType == 0 && pCast->nEnergy < nMagic) {
		Note(pCast, "rune refused, Magic", pCast->nEnergy, 0);
		return 0;
	}
	const int nDone = gpSpells->SkillMissile(szRune, pCast->nTargetX, pCast->nTargetY, pCast->nTargetX, pCast->nTargetY);
	Note(pCast, "rune laid at x", pCast->nTargetX, nDone);
	return nDone;
}
int RuneOfFireCast(const IblisSkillCast *p) { return LayRune(p, "d1s_runeoffire_rune"); }
int RuneOfLightCast(const IblisSkillCast *p) { return LayRune(p, "d1s_runeoflight_rune", 13); }
int RuneOfNovaCast(const IblisSkillCast *p) { return LayRune(p, "d1s_runeofnova_rune", 42); }
int RuneOfImmolationCast(const IblisSkillCast *p) { return LayRune(p, "d1s_runeofimmolation_rune", 42); }
int RuneOfStoneCast(const IblisSkillCast *p) { return LayRune(p, "d1s_runeofstone_rune", 25); }
/* the Guardian stands on a free square near the point (AddGuardian: the first free one of the rings around it); cast
 * at a monster, here the square next to it towards the caster */
/* Apocalypse: laid at the caster */
int ApocalypseCast(const IblisSkillCast *p)
{
	/* its aim, unused by a still missile, carries a draw of the cast, so each cast's missile seeds its own roll */
	const int nDone = gpSpells->SkillMissile("d1s_apocalypse_rune", p->nX, p->nY, p->nX + 1 + (int)(p->nSeed % 61), p->nY);
	Note(p, "apocalypse at x", p->nX, nDone);
	return nDone;
}

/* MI_Apoca, MI_Boom: Apocalypse scans the squares within 8 of where it was cast (rows from the top, each from the
 * left), one monster a tick (here a frame): each it comes to bursts (MIS_BOOM) and takes AddApoca's damage, rolled once a
 * cast, character level x (1 to 6), whole points with no resistance (MISR_NONE: physical here), on the server. Memory
 * 0, 1: the square (row, column) the scan goes on from; 2: the damage. Diablo's Hellfire also needs a clear line to
 * the monster; here a wall doesn't stop it. */
static int D1Random(unsigned int &nSeed, int v);   /* below, with the damage */
void Apocalypse(const IblisMissile *pMissile)
{
	int *m = pMissile->pMemory;
	if (pMissile->bFirst) {
		m[0] = -8;
		m[1] = -8;
		unsigned int nSeed = pMissile->nSeed;
		const int clvl = pMissile->nSize >= (int)(offsetof(IblisMissile, nOwnerLevel) + sizeof(int)) && pMissile->nOwnerLevel > 0
		    ? pMissile->nOwnerLevel : 1;
		m[2] = 0;
		for (int i = 0; i < clvl; i++)
			m[2] += D1Random(nSeed, 6) + 1;
	}
	IblisFoundUnit aUnits[64];
	const int nFound = gpSpells->MissileFindUnits(17, 2, 1, aUnits, 64);
	int nBest = -1, nBestRow = 0, nBestCol = 0;
	for (int i = 0; i < nFound; i++) {
		const int nRow = (aUnits[i].nY - pMissile->nStartY) >> 1, nCol = (aUnits[i].nX - pMissile->nStartX) >> 1;
		if (nRow < -8 || nRow >= 8 || nCol < -8 || nCol >= 8 || nRow < m[0] || (nRow == m[0] && nCol < m[1]))
			continue;
		if (nBest < 0 || nRow < nBestRow || (nRow == nBestRow && nCol < nBestCol)) {
			nBest = i;
			nBestRow = nRow;
			nBestCol = nCol;
		}
	}
	if (nBest < 0) {
		gpSpells->MissileEnd();
		return;
	}
	if (pMissile->bServer)
		gpSpells->SkillDamage(aUnits[nBest].nUnitType, aUnits[nBest].nUnitId, m[2], "phys");
	gpSpells->MissileSpawn("d1s_apocalypse_boom", aUnits[nBest].nX, aUnits[nBest].nY, aUnits[nBest].nX, aUnits[nBest].nY);
	m[0] = nBestRow;
	m[1] = nBestCol + 1;
}

int GuardianCast(const IblisSkillCast *p)
{
	int x = p->nTargetX, y = p->nTargetY;
	if (p->nTargetType >= 0) {
		const int d = Direction8(p->nX - x, p->nY - y);
		x += 2 * kDirX[d];
		y += 2 * kDirY[d];
	}
	const int nDone = gpSpells->SkillMissile("d1s_guardian_rune", x, y, x, y);
	Note(p, "guardian at x", x, nDone);
	return nDone;
}

const int kMostPoints = 6;   /* more than any cloak lets her hold */
/* whether this engine tells what a skill's caster wears (Iblis-Engine 0292) */
bool HasWears()
{
	return gpSpells->nSize >= (int)(offsetof(IblisEngine, SkillWears) + sizeof(void *));
}

/* The Rogue's trap points, with the classes as Diablo II classes (the design's; docs/CLASS_TREES.md): one for each trap she disarms
 * and each of her runes that an enemy sets off, three at most, all fading 15 seconds after the last (the Assassin's charges,
 * 375 frames; Iblis-Engine 0294); her cloaks hold more. Nothing in version 1.0, which has no such state, or for one without Trap Disarm */
int TrapPoint()
{
	/* a Trapper's cloak holds one more, Cutpurse's Mantle two (item_d1trappoints), whose points go after ten seconds */
	int nMost = 3;
	for (int n = 1; n <= 3; n++)
		if (HasWears() && gpSpells->SkillWears("item_d1trappoints", n))
			nMost = 3 + n;
	return gpSpells->SkillCharges("darkening_trappoints", "darkening:Trap Disarm", 1, nMost, DarkeningCasterHasMantle() ? 250 : 375);
}
void TrapSetOff(const IblisMissile *pMissile, int nType, unsigned int nId)
{
	if (!pMissile->bServer || nType != IBLIS_UNIT_MONSTER)
		return;
	const int nFlags = gpSpells->SkillUnitMonster(nType, nId, 0);
	if (nFlags >= 0 && !(nFlags & IBLIS_MONSTER_PLAYERS))
		TrapPoint();
}

/* The Rogue's Pinning Shot (the design's, no spell of Diablo's; Iblis-Engine 0296): the arrow lands, a trap point is spent and what it
 * hit is held where it stands for 2 seconds, a champion or unique for 1, the arrow in its foot; it still turns and strikes. With
 * no point it is an arrow */
void PinningShotHit(const IblisMissileHit *pHit)
{
	if (pHit->bKilled || pHit->nTargetType != IBLIS_UNIT_MONSTER)
		return;
	if (gpSpells->SkillCharges("darkening_trappoints", 0, 0, 3, 375) <= 0)
		return;
	const int nFlags = gpSpells->SkillUnitMonster(pHit->nTargetType, pHit->nTargetId, 0);
	const bool bShort = nFlags >= 0 && (nFlags & (IBLIS_MONSTER_UNIQUE | IBLIS_MONSTER_CHAMPION));
	if (!gpSpells->SkillState(pHit->nTargetType, pHit->nTargetId, "darkening_pinned", bShort ? 25 : 50, "state_rooted", 1))
		return;   /* nothing holds it (a state doesn't take): the point is kept */
	gpSpells->SkillCharges("darkening_trappoints", 0, -1, 3, 375);
	gpSpells->SkillMissile(bShort ? "d1s_pin_footshort" : "d1s_pin_foot", pHit->nTargetX + 2, pHit->nTargetY + 2,
	    pHit->nTargetX + 2, pHit->nTargetY + 2);
	gpSpells->Log("Pinning Shot: held");
}

/* The Rogue's Tripwire Shot (the design's, no spell of Diablo's; Iblis-Engine 0298): an arrow for each trap point held, one without
 * (its skills.txt calc1). Each comes down where it was aimed, or stops in what it hits, and one shot with points leaves a snare there.
 * Memory 0 on the server: 1 a plain arrow, 2 one that leaves a snare; 1: its points are spent; 2: its snare is laid. The points go four frames on, when each side
 * has made its arrows by their number, or when the first arrow lands */
void SpendPoints(int *m)
{
	if (m[1])
		return;
	m[1] = 1;
	gpSpells->SkillCharges("darkening_trappoints", 0, -kMostPoints, kMostPoints, 375);
}
bool HoldsPoints(int *m)
{
	if (!m[0])
		m[0] = gpSpells->SkillCharges("darkening_trappoints", 0, 0, 3, 375) > 0 ? 2 : 1;
	return m[0] == 2;
}
void TripwireLay(int *m, int nX, int nY)
{
	SpendPoints(m);
	m[2] = 1;
	gpSpells->SkillMissile("d1s_trip_snare", nX, nY, nX, nY);
}
void TripwireArrow(const IblisMissile *p)
{
	const bool bSnares = p->bServer && HoldsPoints(p->pMemory);
	if (bSnares && p->nAge >= 4)
		SpendPoints(p->pMemory);
	const int dx = p->nAimX - p->nStartX, dy = p->nAimY - p->nStartY;
	if ((p->nX - p->nStartX) * dx + (p->nY - p->nStartY) * dy < dx * dx + dy * dy)
		return;
	if (bSnares)
		TripwireLay(p->pMemory, p->nX, p->nY);
	gpSpells->MissileEnd();
}
/* stopped by a wall, or spent before it got there: the snare is where it stopped (what it hit has its own, below) */
void TripwireStop(const IblisMissile *p)
{
	if (HoldsPoints(p->pMemory) && !p->pMemory[2])
		TripwireLay(p->pMemory, p->nX, p->nY);
}
void TripwireHit(const IblisMissileHit *pHit)
{
	int aNone[8] = { 0 };
	int *m = pHit->nSize >= (int)sizeof(IblisMissileHit) && pHit->pMemory ? pHit->pMemory : aNone;
	if (!HoldsPoints(m))
		return;
	TripwireLay(m, pHit->nTargetX, pHit->nTargetY);
}
/* The snare: the first enemy within two sub-tiles that nothing holds yet is held as Pinning Shot holds, 2 seconds and 2 frames a rank,
 * a champion or unique half that, and the snare is gone. It gives no trap point: it was made of one. A client can't tell a friend's
 * monster, so it waits for the server's unseen sign on the snare's own spot */
void TripwireSnare(const IblisMissile *p)
{
	int nX, nY;
	if (!p->bServer) {
		if (gpSpells->MissileFindMissile("d1s_trip_gone", 1, &nX, &nY))
			gpSpells->MissileEnd();
		return;
	}
	IblisFoundUnit aUnits[16];
	const int nFound = gpSpells->MissileFindUnits(2, 2, 1, aUnits, 16);
	for (int i = 0; i < nFound; i++) {
		const IblisFoundUnit &t = aUnits[i];
		const int nFlags = gpSpells->SkillUnitMonster(t.nUnitType, t.nUnitId, 0);
		if (nFlags < 0 || (nFlags & IBLIS_MONSTER_PLAYERS) || gpSpells->SkillStateLeft(t.nUnitType, t.nUnitId, "darkening_pinned") > 0)
			continue;
		const bool bShort = (nFlags & (IBLIS_MONSTER_UNIQUE | IBLIS_MONSTER_CHAMPION)) != 0;
		const int nHold = 48 + 2 * p->nSkillLevel;
		if (!gpSpells->SkillState(t.nUnitType, t.nUnitId, "darkening_pinned", bShort ? nHold / 2 : nHold, "state_rooted", 1))
			continue;
		gpSpells->SkillMissile(bShort ? "d1s_trip_footshort" : "d1s_trip_foot", t.nX + 2, t.nY + 2, t.nX + 2, t.nY + 2);
		gpSpells->SkillMissile("d1s_trip_gone", p->nX, p->nY, p->nX, p->nY);
		gpSpells->Log("Tripwire Shot: held");
		gpSpells->MissileEnd();
		return;
	}
}

/* The Rogue's Deadeye (the design's; Iblis-Engine 0299): one arrow; made while she holds trap points it is sure (its skills.txt SureStat)
 * and carries each point's strength (calc5). The points go as Tripwire Shot's do, four frames on or as it first lands */
void DeadeyeArrow(const IblisMissile *p)
{
	if (p->bServer && HoldsPoints(p->pMemory) && p->nAge >= 4)
		SpendPoints(p->pMemory);
}
void DeadeyeStop(const IblisMissile *p)
{
	if (HoldsPoints(p->pMemory))
		SpendPoints(p->pMemory);
}
void DeadeyeHit(const IblisMissileHit *pHit)
{
	int aNone[8] = { 0 };
	int *m = pHit->nSize >= (int)sizeof(IblisMissileHit) && pHit->pMemory ? pHit->pMemory : aNone;
	if (HoldsPoints(m))
		SpendPoints(m);
}

/* The Rogue's Bone Arrow (the design's; Iblis-Engine 0636's DefenseIgnored): it breaks up in what it hits */
void BoneArrowHit(const IblisMissileHit *pHit)
{
	gpSpells->SkillMissile("d1s_bone_burst", pHit->nTargetX, pHit->nTargetY, pHit->nTargetX, pHit->nTargetY);
}

/* The Rogue's Burning Oil (the design's, on Diablo's fire arrows; Iblis-Engine 0600): for 30 seconds, and 3 more a rank, every shot of hers
 * bursts into fire where it lands. Diablo's fire arrow does that by itself (MIS_FARROW: MI_LArrow turns it into MFILE_MAGBLOS, which burns
 * what is on its square). The burst's damage is this skill's own, at her rank, once, to each enemy within two sub-tiles */
int BurningOilCast(const IblisSkillCast *p)
{
	return gpSpells->SkillState(p->nCasterType, p->nCasterId, "darkening_burningoil", 675 + 75 * p->nSkillLevel, 0, 0);
}
void BurningOilLand(const IblisArrowLand *p)
{
	if (gpSpells->SkillAs("darkening:Oil Coating", 0) > 0)
		gpSpells->SkillMissile("d1s_oil_burst", p->nX, p->nY, p->nX, p->nY);
}
void BurningOilBurst(const IblisMissile *p)
{
	if (!p->bFirst || !p->bServer)
		return;
	IblisFoundUnit aUnits[16];
	const int nFound = gpSpells->MissileFindUnits(2, 2, 1, aUnits, 16);
	for (int i = 0; i < nFound; i++) {
		const int nFlags = gpSpells->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		if (nFlags >= 0 && !(nFlags & IBLIS_MONSTER_PLAYERS))
			gpSpells->SkillHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 100);
	}
}

/* The Rogue's Invisibility (the design's: the name of a spell Diablo cut, on the Hidden's ways; Iblis-Engine 0601): no monster finds her
 * until she attacks or one with nothing in the way is within five squares, four from the 7th rank, three from the 13th and two from the
 * 19th (MAI_Sneak shows a Hidden within 5 - _mint squares, _mint 0 to 3). Ten minutes at the most */
int InvisibilityCast(const IblisSkillCast *p)
{
	int nSquares = 5 - (p->nSkillLevel - 1) / 6;
	if (nSquares < 2)
		nSquares = 2;
	return gpSpells->SkillState(p->nCasterType, p->nCasterId, "darkening_unseen", 25 * 600, "state_unseen", 2 * nSquares);
}

/* The Warrior's Blood Ritual, a spell Diablo has a name, an icon and a mana cost for (spelldat's SPL_BLODRIT, which casts nothing): he
 * pays a tenth of his most life and has 60 percent of it as mana, 10 more a rank. Refused when he hasn't more than that, or no
 * mana to fill */
int BloodRitualCast(const IblisSkillCast *p)
{
	const int nPaid = p->nMaxLife / 10 > 0 ? p->nMaxLife / 10 : 1;
	if (p->nCasterType != IBLIS_UNIT_PLAYER || p->nLife <= nPaid || p->nMana >= p->nMaxMana)
		return 0;
	const int nMana = nPaid * (50 + 10 * p->nSkillLevel) / 100;
	gpSpells->SkillLifeCost(nPaid);
	gpSpells->SkillHeal(p->nCasterType, p->nCasterId, 0, nMana > 0 ? nMana : 1);
	return gpSpells->SkillMissile("d1s_ritual_burst", p->nX - 1, p->nY - 1, p->nX - 1, p->nY - 1);   /* drawn before him, so never over his body */
}

/* The Warrior's Shield Glare (the design's own): the enemies in the quarter circle before him, to 10 sub-tiles and half a one more a rank,
 * blinded as Diablo II's Dim Vision blinds and for its time, 7 seconds and 2 a rank; the flash before him */
int ShieldGlareCast(const IblisSkillCast *p)
{
	if (gpSpells->nSize < (int)(offsetof(IblisEngine, SkillBlindFront) + sizeof(void *)))
		return 0;
	int nX = p->nTargetX, nY = p->nTargetY;
	if (nX == p->nX && nY == p->nY)
		nX++, nY++;   /* at his own feet: before him as he is drawn */
	const int nDx = nX - p->nX, nDy = nY - p->nY;
	/* the flash as far from him on the screen every way he faces, so it is never over his body: a sub-tile is 16 pixels across and 8 down */
	const int nU = 16 * (nDx - nDy), nV = 8 * (nDx + nDy);
	int nLen = 1;
	while (nLen * nLen < nU * nU + nV * nV)
		nLen++;
	const int nAway = 64 + (nV > 0 ? 12 * nV : 24 * -nV) / nLen;
	const int nAtU = nU * nAway / nLen, nAtV = nV * nAway / nLen;
	const int nTwoX = nAtU + 2 * nAtV, nTwoY = 2 * nAtV - nAtU;   /* 32nds of a sub-tile */
	const int nAtX = p->nX + (nTwoX + (nTwoX > 0 ? 16 : -16)) / 32, nAtY = p->nY + (nTwoY + (nTwoY > 0 ? 16 : -16)) / 32;
	const int nBlind = gpSpells->SkillBlindFront(nX, nY, 10 + p->nSkillLevel / 2, 16, 175 + 50 * (p->nSkillLevel - 1));
	Note(p, "blinds before him, monsters", nBlind, 1);
	return gpSpells->SkillMissile("d1s_glare_flash", nAtX, nAtY, nAtX, nAtY);
}

/* The Warrior's Stone Skin, the Gargoyles' stone (monster.cpp M_StartHeal and M_DoHeal: a gargoyle heals between 1/64 and 1/128 of its most
 * life a tick, and wakes when it is whole): he stands as a statue until he is whole, a second at least, healing 1/128 of his life a tick
 * at the first rank to 1/64 at the 17th. The state's stat is how many blows the stone takes (darkening_warrior.cpp's Stone): one, as a
 * gargoyle's (CheckMonsterHit), and one more every four ranks. What is left of Rage's weakness is cut by 27 to 75 percent */
int StoneSkinCast(const IblisSkillCast *p)
{
	if (p->nCasterType != IBLIS_UNIT_PLAYER || p->nMaxLife <= 0 || gpSpells->nSize < (int)(offsetof(IblisEngine, SkillStateSooner) + sizeof(void *)))
		return 0;
	const int nPart = p->nSkillLevel >= 17 ? 64 : 132 - 4 * p->nSkillLevel;
	const int nHeal = p->nMaxLife * 256 / nPart * 20 / 25 + 1;   /* 256ths a frame */
	int nFrames = ((p->nMaxLife - p->nLife) * 256 + nHeal - 1) / nHeal;
	if (nFrames < 25)
		nFrames = 25;
	const int nWeary = gpSpells->SkillStateLeft(p->nCasterType, p->nCasterId, "darkening_fatigue");
	if (nWeary > 0) {
		const int nCut = p->nSkillLevel >= 20 ? 75 : 25 + p->nSkillLevel * 5 / 2;
		Note(p, "is weary for, frames", gpSpells->SkillStateSooner(p->nCasterType, p->nCasterId, "darkening_fatigue", nWeary * nCut / 100), 1);
	}
	char szStats[64];
	snprintf(szStats, sizeof(szStats), "hpregen=%d;darkening_stone=%d", nHeal, 1 + p->nSkillLevel / 4);
	const int nDone = gpSpells->SkillStates(p->nCasterType, p->nCasterId, "darkening_stoneskin", nFrames, szStats, NULL, 0, 0);
	Note(p, "is stone for, frames", nFrames, nDone);
	return nDone;
}

/* The Warrior's Etherealize, the spell Diablo finished and gave no book (AddEtherealize: 8 ticks a character level, an eighth more for each
 * spell level, compounded, its ring over him; M_TryH2HHit and PlayerMHit: no blow and no arrow lands). Here its length is a level 12
 * character's, the level it is learned at, and a rank adds an eighth of that: 5.4 seconds at the first, 16.8 at the 20th */
int EtherealizeCast(const IblisSkillCast *p)
{
	const int nFrames = 8 * 12 * 25 / 20 * (8 + p->nSkillLevel) / 8;
	const int nDone = gpSpells->SkillState(p->nCasterType, p->nCasterId, "darkening_etherealize", nFrames, "state_untouched", 1);
	Note(p, "is untouched for, frames", nFrames, nDone);
	return nDone;
}

/* The Warrior's Challenge (the design's own): Diablo II's Taunt on every enemy within 12 sub-tiles of him, half a one more a rank */
int ChallengeCast(const IblisSkillCast *p)
{
	if (gpSpells->nSize < (int)(offsetof(IblisEngine, SkillTauntAround) + sizeof(void *)))
		return 0;
	Note(p, "challenges, monsters", gpSpells->SkillTauntAround(12 + p->nSkillLevel / 2), 1);
	return 1;
}

/* The Sorcerer's Identify (Hellfire's spell, never finished: AddIdentify shows the cursor and takes the mana, as here): the item he picks,
 * and with each rank after the first one more of those he wears or carries */
int IdentifyCast(const IblisSkillCast *p)
{
	if (p->nTargetType != 4   /* an item */)
		return gpSpells->SkillTargetItem(0);
	IblisUserItem aItems[160];
	const int nAll = gpSpells->UserItems(aItems, 160), nItems = nAll < 160 ? nAll : 160;
	int nDone = 0;
	for (int nPass = 0; nPass < 2; nPass++)   /* the one he picked first */
		for (int i = 0; i < nItems && nDone < p->nSkillLevel; i++)
			if (!aItems[i].bIdentified && (aItems[i].nItemId == p->nTargetId) == !nPass && (!nPass || aItems[i].nPlace < 3))
				nDone += gpSpells->UserIdentifyItem(aItems[i].nItemId) != 0;
	Note(p, "items identified", nDone, 1);
	return 1;
}

/* Staff Lore: while he holds a staff, asked each second and as he pays for a spell, a state with Diablo II's masteries of fire, lightning
 * and magic, 10 percent and 4 more a rank, and each spell for less mana, 5 percent at the first rank towards 40 (Diablo II's dm); the
 * stat is the rank. (Bound to the staff by the passive's own passiveitype, Diablo II keeps a mastery where only a weapon's blow finds it.)
 * pMemory[0]: the rank the state was given at */
static void StaffLore(IblisWornEffect *p)
{
	static const char *const kHeld = "darkening_stafflored";
	if (p->nEvent != IBLIS_WORN_CAST && p->nEvent != IBLIS_WORN_SECOND && p->nEvent != IBLIS_WORN_SWITCH)
		return;
	const int nRank = p->nEffect, nLeft = gpSpells->WornStateLeft(kHeld);
	if (!gpSpells->WornItemType("staf")) {
		if (nLeft > 0)
			gpSpells->WornState(kHeld, 0, 0);
		return;
	}
	if (nLeft < 25 * 60 || p->pMemory[0] != nRank) {
		const int nMore = 10 + 4 * (nRank - 1);
		char szStats[112];
		snprintf(szStats, sizeof(szStats), "passive_fire_mastery=%d;passive_ltng_mastery=%d;passive_mag_mastery=%d", nMore, nMore, nMore);
		gpSpells->WornState(kHeld, 25 * 3600, szStats);
		p->pMemory[0] = nRank;
	}
	if (p->nEvent == IBLIS_WORN_CAST)
		p->nPercent = 100 - (5 + 35 * (110 * nRank / (nRank + 6)) / 100);
}

/* Enchantment (the design's; Diablo II's items that cast when struck): when he is hit (Mana Shield takes the hurt, not the hit), his staff's spell may cast itself at it, for one of the
 * staff's charges and nothing else, at most once in two seconds; the stat is the rank, 10 percent at the first and 2 more a rank. At the best of
 * the staff's own level, his rank in the spell and his rank in this. A spell no item can cast (skills.txt's ItemEffect, tools/spell_pack.py ITEM_CASTS:
 * those that carry him off, open a door, find or mend something) stays in the staff; and what heals, fills or shields him waits until he
 * needs it. pMemory[0]: the frame it may next do so */
static void Enchantment(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_STRUCK || p->nTargetType != IBLIS_UNIT_MONSTER || (int)p->nFrame < p->pMemory[0])
		return;
	char szSpell[64];
	int nLevel = 0;
	if (gpSpells->HeldCharges("staf", 0, szSpell, sizeof(szSpell), &nLevel) < 0)
		return;
	const int nRank = p->nEffect;
	if (gpSpells->WornRandom(100) >= 10 + 2 * (nRank - 1))
		return;
	const int nLife = p->nLife - p->nDamage;
	if ((!strcmp(szSpell, "darkening:healing") && nLife > p->nMaxLife / 4 * 3)
	    || ((!strcmp(szSpell, "darkening:mana") || !strcmp(szSpell, "darkening:the magi")) && p->nMana > p->nMaxMana / 4 * 3)
	    || (!strcmp(szSpell, "darkening:mana shield") && gpSpells->WornStateLeft("energyshield") > 0))
		return;
	const int nOwn = gpSpells->OwnSkillLevel(szSpell);
	nLevel = nLevel > nOwn ? nLevel : nOwn;
	nLevel = nLevel > nRank ? nLevel : nRank;
	if (!gpSpells->CastAs(szSpell, nLevel, 1, 0, 0))
		return;
	p->pMemory[0] = (int)p->nFrame + 50;
	const int nLeft = gpSpells->HeldCharges("staf", 1, 0, 0, 0);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "Enchantment: %s at %d casts itself, charges left %d", szSpell, nLevel, nLeft);
	gpSpells->Log(szLine);
}

/* Jester's Gambit (Hellfire's Jester, a staff's spell that is another each time): three of his staff's charges for one of his trees' spells, whether he has it
 * or not, two levels above his own rank in it and one more every two ranks of this. The spells that strike or hold an enemy: what he calls to
 * his side would take the place of what is there, and the rest he casts for a reason */
int JesterCast(const IblisSkillCast *p)
{
	static const char *const kSpells[] = { "Charged Bolt", "Firebolt", "Inferno", "Lightning", "Fireball", "Chain Lightning", "Flame Wave", "Immolation", "Nova",
		"Apocalypse", "Stone Curse", "Elemental", "Magma Spit", "Mind Mace", "Void Rift", "Doom Serpents" };
	const int nSpells = (int)(sizeof(kSpells) / sizeof(kSpells[0]));
	if (p->nCasterType != IBLIS_UNIT_PLAYER || gpSpells->HeldCharges("staf", 3, 0, 0, 0) < 0)
		return 0;
	const int nFirst = gpSpells->SkillRandom(nSpells);
	for (int i = 0; i < nSpells; i++) {   /* the next when one can't be: Stone Curse at no one */
		const std::string sSpell = std::string("darkening:") + kSpells[(nFirst + i) % nSpells];
		if (p->nTargetType != IBLIS_UNIT_MONSTER && sSpell == "darkening:Stone Curse")
			continue;
		const int nLevel = gpSpells->OwnSkillLevel(sSpell.c_str()) + 2 + p->nSkillLevel / 2;
		if (gpSpells->CastAs(sSpell.c_str(), nLevel, 0, p->nTargetX, p->nTargetY)) {
			char szLine[128];
			snprintf(szLine, sizeof(szLine), "Jester's Gambit: %s at %d", sSpell.c_str(), nLevel);
			gpSpells->Log(szLine);
			return 1;
		}
	}
	return 1;
}

/* Arcane Form (the design's, after Diablo III's Archon): for 15 seconds and half a one more a rank he is arcane power himself, drawn as light
 * (Iblis-Engine 0619): his fire, lightning and magic hit 20 percent harder and 2 more a rank, he takes 20 percent less of any blow or spell and 1 more a
 * rank, and once a second it leaps from him at the nearest enemies, one and one more every five ranks. Each enemy he kills puts off its end a second, to at
 * most its whole length from then. Its rest is the skill's own cooldown (skills.txt localdelay). The stat is the rank */
static int ArcaneFrames(int nRank)
{
	return (30 + nRank) * 25 / 2;
}
int ArcaneFormCast(const IblisSkillCast *p)
{
	const int nMore = 20 + 2 * (p->nSkillLevel - 1);
	char szStats[160];
	snprintf(szStats, sizeof(szStats), "darkening_arcane=%d;passive_fire_mastery=%d;passive_ltng_mastery=%d;passive_mag_mastery=%d", p->nSkillLevel, nMore, nMore, nMore);
	const int nDone = gpSpells->SkillStates(p->nCasterType, p->nCasterId, "darkening_arcaneform", ArcaneFrames(p->nSkillLevel), szStats, NULL, 0, 0);
	Note(p, "becomes arcane power, frames", ArcaneFrames(p->nSkillLevel), nDone);
	return nDone;
}
static void ArcaneForm(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_STRUCK)
		p->nPercent = p->nPercent * (80 - (p->nEffect - 1)) / 100;
	else if (p->nEvent == IBLIS_WORN_KILL)
		gpSpells->WornStateLonger("darkening_arcaneform", 25, ArcaneFrames(p->nEffect));
	else if (p->nEvent == IBLIS_WORN_SECOND)
		gpSpells->CastAs("darkening:Arcane Bolts", p->nEffect, 0, 1, 1);
}
/* the bolts of a second: an unseen missile where he stands looks for who is near, and throws them (a skill.cast behaviour can't look) */
int ArcaneBoltsCast(const IblisSkillCast *p)
{
	return gpSpells->SkillMissile("d1s_arcane_seek", p->nX, p->nY, p->nX, p->nY);
}
void ArcaneSeek(const IblisMissile *p)
{
	if (!p->bServer || !p->bFirst)
		return;
	IblisFoundUnit aUnits[48];
	const int nFound = gpSpells->MissileFindUnits(16, 2, 1, aUnits, 48), nMost = 1 + p->nSkillLevel / 5;
	int nBolts = 0;
	for (int i = 0; i < nFound && nBolts < nMost; i++) {
		const int nFlags = gpSpells->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		if (nFlags >= 0 && !(nFlags & IBLIS_MONSTER_PLAYERS))
			nBolts += gpSpells->SkillMissile("d1s_arcane_bolt", p->nX, p->nY, aUnits[i].nX, aUnits[i].nY) != 0;
	}
	gpSpells->MissileEnd();
}

/* The Sorcerer's Magma Spit (the design's, the Magma Demons' own ball): thrown in an arc to the place he points at, over whoever is between;
 * there, or at a wall on the way, it bursts on every enemy within three sub-tiles, once, and a pool of it burns for three seconds. Each side
 * flies its own ball; the server makes the burst and the pool, and its clients are sent them. pMemory[0]: how far it was from the place a
 * frame ago, squared, and 1; [1] and [2]: where it was then, the last open place before a wall */
int MagmaCast(const IblisSkillCast *p)
{
	if (gpSpells->nSize < (int)(offsetof(IblisEngine, MissileLob) + sizeof(void *)))
		return 0;
	return gpSpells->SkillMissile("d1s_magma_ball", p->nX, p->nY, p->nTargetX, p->nTargetY);
}
void MagmaLand(const IblisMissile *p)
{
	if (!p->bServer)
		return;
	IblisFoundUnit aUnits[32];
	const int nFound = gpSpells->MissileFindUnits(3, 2, 1, aUnits, 32);
	int nHit = 0;
	for (int i = 0; i < nFound; i++) {
		const int nFlags = gpSpells->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		if (nFlags >= 0 && !(nFlags & IBLIS_MONSTER_PLAYERS)) {
			gpSpells->SkillHit(aUnits[i].nUnitType, aUnits[i].nUnitId, 100);
			nHit++;
		}
	}
	const bool bWall = p->pMemory[1] && (p->nX != p->nAimX || p->nY != p->nAimY);
	const int nX = bWall ? p->pMemory[1] : p->nX, nY = bWall ? p->pMemory[2] : p->nY;
	gpSpells->SkillMissile("d1s_magma_burst", nX, nY, nX, nY);
	gpSpells->SkillMissile("d1s_magma_pool", nX, nY, nX, nY);
	static const int kFires[5][2] = { { 0, 0 }, { 2, 0 }, { -2, 0 }, { 0, 2 }, { 0, -2 } };   /* one alone as wide as the pool goes out beside a wall */
	for (const auto &a : kFires)
		gpSpells->SkillMissile("d1s_magma_ember", nX + a[0], nY + a[1], nX + a[0], nY + a[1]);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "Magma Spit: lands at %d,%d (aimed at %d,%d) after %d frames, on %d", nX, nY, p->nAimX, p->nAimY, p->nAge, nHit);
	gpSpells->Log(szLine);
}
void MagmaFly(const IblisMissile *p)
{
	const int nX = p->nAimX - p->nX, nY = p->nAimY - p->nY, nWay = nX * nX + nY * nY;
	if (p->bFirst) {
		const int nHigh = 24 + 4 * (abs(nX) > abs(nY) ? abs(nX) : abs(nY));
		gpSpells->MissileLob(nHigh < 110 ? nHigh : 110);
	}
	if (nWay > 0 && (!p->pMemory[0] || nWay < p->pMemory[0]) && p->nAge < p->nFrames - 2) {
		p->pMemory[0] = nWay + 1;
		p->pMemory[1] = p->nX;
		p->pMemory[2] = p->nY;
		return;
	}
	MagmaLand(p);
	gpSpells->MissileEnd();
}

/* The Rogue's Arrow Trap (the design's; the plate that sets off Diablo's wall traps, and their arrow): laid where she points, or at the last open floor before
 * a wall, it shoots at the nearest enemy within twenty sub-tiles with nothing in the way, twice a second, 5 arrows at the first rank and 15 at the twentieth, and is
 * gone with the last of them or after thirty seconds. The first arrow to hit gives her a trap point. The skill's text (tools/spell_pack.py) has these numbers too.
 * The server alone shoots; a client's plate goes at its unseen sign */
int ArrowTrapCast(const IblisSkillCast *p)
{
	return gpSpells->SkillMissile("d1s_atrap_seed", p->nX, p->nY, p->nTargetX, p->nTargetY);
}
void ArrowTrapLay(const IblisMissile *p)   /* pMemory as Magma Spit's */
{
	if (!p->bServer)
		return;
	const bool bWall = p->pMemory[1] && (p->nX != p->nAimX || p->nY != p->nAimY);
	const int nX = bWall ? p->pMemory[1] : p->nX, nY = bWall ? p->pMemory[2] : p->nY;
	gpSpells->SkillMissile("d1s_atrap_plate", nX, nY, nX, nY);
}
void ArrowTrapFly(const IblisMissile *p)
{
	const int nX = p->nAimX - p->nX, nY = p->nAimY - p->nY, nWay = nX * nX + nY * nY;
	if (nWay > 0 && (!p->pMemory[0] || nWay < p->pMemory[0]) && p->nAge < p->nFrames - 2) {
		p->pMemory[0] = nWay + 1;
		p->pMemory[1] = p->nX;
		p->pMemory[2] = p->nY;
		return;
	}
	ArrowTrapLay(p);
	gpSpells->MissileEnd();
}
/* the traps that have yet to give their point: by who laid them, and where */
std::set<std::tuple<unsigned int, int, int>> &ArrowTrapsNew()
{
	static std::set<std::tuple<unsigned int, int, int>> t;
	return t;
}
void ArrowTrapPlate(const IblisMissile *p)
{
	int nX, nY;
	if (!p->bServer) {
		if (gpSpells->MissileFindMissile("d1s_atrap_gone", 1, &nX, &nY))
			gpSpells->MissileEnd();
		return;
	}
	const auto tKey = std::make_tuple(p->nOwnerId, p->nStartX, p->nStartY);
	int *m = p->pMemory;   /* the arrows shot, and the age at which it shoots next */
	if (p->bFirst) {
		ArrowTrapsNew().insert(tKey);
		m[1] = 15;
	}
	if (p->nAge >= p->nFrames - 1)
		ArrowTrapsNew().erase(tKey);
	if (p->nAge < m[1])
		return;
	IblisFoundUnit aUnits[16];
	const int nFound = gpSpells->MissileFindUnits(20, 2, 1, aUnits, 16);
	for (int i = 0; i < nFound; i++) {
		const int nFlags = gpSpells->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		int nLife = 0, nMost = 0;
		if (nFlags < 0 || (nFlags & IBLIS_MONSTER_PLAYERS) || !gpSpells->SkillUnitLife(aUnits[i].nUnitType, aUnits[i].nUnitId, &nLife, &nMost) || nLife <= 0)
			continue;
		gpSpells->SkillMissile("d1s_atrap_arrow", p->nX, p->nY, aUnits[i].nX, aUnits[i].nY);
		gpSpells->SkillMissile("d1s_atrap_press", p->nX, p->nY, p->nX, p->nY);
		m[1] = p->nAge + 12;
		if (++m[0] >= 5 + (p->nSkillLevel - 1) * 10 / 19) {
			gpSpells->SkillMissile("d1s_atrap_gone", p->nX, p->nY, p->nX, p->nY);
			gpSpells->MissileEnd();
		}
		return;
	}
	m[1] = p->nAge + 5;
}
void ArrowTrapArrow(const IblisMissile *p)
{
	if (p->bServer && p->bFirst) {
		p->pMemory[0] = p->nStartX;
		p->pMemory[1] = p->nStartY;
	}
}
void ArrowTrapHit(const IblisMissileHit *pHit)
{
	if (pHit->nTargetType != IBLIS_UNIT_MONSTER || pHit->nSize < (int)sizeof(IblisMissileHit) || !pHit->pMemory)
		return;
	for (auto it = ArrowTrapsNew().begin(); it != ArrowTrapsNew().end(); ++it)   /* its first frame has moved the arrow off the plate a little */
		if (std::get<0>(*it) == pHit->nOwnerId && abs(std::get<1>(*it) - pHit->pMemory[0]) <= 2 && abs(std::get<2>(*it) - pHit->pMemory[1]) <= 2) {
			ArrowTrapsNew().erase(it);
			TrapPoint();
			return;
		}
}

/* The Sorcerer's Void Rift (the design's own): a hole opened in the floor where he points. The engine draws in what stands within ten sub-tiles
 * and slows it (missile server do 51); here it crushes them, a quarter of the skill's damage once a second, and all of it within five as it falls
 * in on itself at the end */
int VoidCast(const IblisSkillCast *p)
{
	return gpSpells->SkillMissile("d1s_void_seed", p->nX, p->nY, p->nTargetX, p->nTargetY);
}
/* what opens it: unseen, it flies to the place he points at, and the hole is there, or at the last open floor before a wall. pMemory as Magma Spit's */
void VoidOpen(const IblisMissile *p)
{
	if (!p->bServer)
		return;
	const bool bWall = p->pMemory[1] && (p->nX != p->nAimX || p->nY != p->nAimY);
	const int nX = bWall ? p->pMemory[1] : p->nX, nY = bWall ? p->pMemory[2] : p->nY;
	gpSpells->SkillMissile("d1s_void_half", nX, nY, nX, nY);   /* the picture's other half */
	gpSpells->SkillMissile("d1s_void_rift", nX, nY, nX, nY);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "Void Rift: opens at %d,%d (aimed at %d,%d)", nX, nY, p->nAimX, p->nAimY);
	gpSpells->Log(szLine);
}
void VoidFly(const IblisMissile *p)
{
	const int nX = p->nAimX - p->nX, nY = p->nAimY - p->nY, nWay = nX * nX + nY * nY;
	if (nWay > 0 && (!p->pMemory[0] || nWay < p->pMemory[0]) && p->nAge < p->nFrames - 2) {
		p->pMemory[0] = nWay + 1;
		p->pMemory[1] = p->nX;
		p->pMemory[2] = p->nY;
		return;
	}
	VoidOpen(p);
	gpSpells->MissileEnd();
}
int VoidCrush(int nRadius, int nPercent)
{
	IblisFoundUnit aUnits[48];
	const int nFound = gpSpells->MissileFindUnits(nRadius, 2, 1, aUnits, 48);
	int nHit = 0;
	for (int i = 0; i < nFound; i++) {
		const int nFlags = gpSpells->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		if (nFlags >= 0 && !(nFlags & IBLIS_MONSTER_PLAYERS)) {
			gpSpells->SkillHit(aUnits[i].nUnitType, aUnits[i].nUnitId, nPercent);
			nHit++;
		}
	}
	return nHit;
}
void VoidRift(const IblisMissile *p)
{
	if (!p->bServer || p->pMemory[0])
		return;
	if (p->nAge && p->nAge % 25 == 0 && p->nAge < p->nFrames - 6)
		VoidCrush(10, 25);
	if (p->nAge < p->nFrames - 6)
		return;
	p->pMemory[0] = 1;   /* as it closes */
	const int nHit = VoidCrush(5, 100);
	gpSpells->SkillMissile("d1s_void_crush", p->nX, p->nY, p->nX, p->nY);
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "Void Rift: falls in at %d,%d after %d frames, on %d", p->nX, p->nY, p->nAge, nHit);
	gpSpells->Log(szLine);
}

/* The Sorcerer's Doom Serpents (the spell Diablo cut, which its table has as lightning): each of them hunts on its own, winding from side to side, for
 * the enemy nearest it, bites it, and goes on to another, or back to that one when it is alone; after two bites it is gone. The server alone knows
 * who is an enemy and flies them, unseen (d1s_serpent_hunt), from one whole sub-tile to another by one of sixteen ways, four frames each; each such
 * stretch is a still missile, the picture of a serpent passing down it (d1s_serpent_way0 to 15, tools/spell_pack.py serpent_way). pMemory: 0 the way it
 * heads, 1 the stretches made, by which it winds, 2 bites done, 3 and 4 the last it bit and frames until it bites again, 5 frames to its next stretch,
 * 6 and 7 where that is from */
const int kSerpentBites = 2, kSerpentStep = 4;
const int kSerpentWays[16][2] = { { 3, 0 }, { 3, 1 }, { 2, 2 }, { 1, 3 }, { 0, 3 }, { -1, 3 }, { -2, 2 }, { -3, 1 }, { -3, 0 }, { -3, -1 }, { -2, -2 }, { -1, -3 }, { 0, -3 }, { 1, -3 }, { 2, -2 }, { 3, -1 } };
int SerpentWay(int nX, int nY)
{
	return (int)lround(atan2((double)nY, (double)nX) * 8 / 3.14159265) & 15;
}
int SerpentsCast(const IblisSkillCast *p)
{
	const int nSerpents = 3 + p->nSkillLevel / 10;   /* as its text says (skills.txt calc1) */
	const double fAim = atan2((double)(p->nTargetY - p->nY), (double)(p->nTargetX - p->nX));
	int nDone = 0;
	for (int i = 0; i < nSerpents && i < 12; i++) {
		const double f = fAim + (nSerpents > 1 ? (i - (nSerpents - 1) / 2.0) * (nSerpents > 5 ? 3.0 / nSerpents : 0.6) : 0);
		nDone += gpSpells->SkillMissile("d1s_serpent_hunt", p->nX, p->nY, p->nX + (int)lround(20 * cos(f)), p->nY + (int)lround(20 * sin(f)));
	}
	return nDone > 0;
}
void SerpentHunt(const IblisMissile *p)
{
	if (!p->bServer)
		return;
	int *m = p->pMemory;
	if (p->bFirst) {
		m[0] = SerpentWay(p->nAimX - p->nX, p->nAimY - p->nY);
		m[1] = p->nSeed % 6;
		m[5] = 3;   /* clear of him first */
	}
	IblisFoundUnit aUnits[48], *pPrey = NULL;
	const int nFound = gpSpells->MissileFindUnits(22, 2, 1, aUnits, 48);
	for (int i = 0; i < nFound; i++) {   /* the nearest first; the one just bitten last */
		const int nFlags = gpSpells->SkillUnitMonster(aUnits[i].nUnitType, aUnits[i].nUnitId, 0);
		if (nFlags < 0 || (nFlags & IBLIS_MONSTER_PLAYERS))
			continue;
		if (!pPrey || (int)pPrey->nUnitId == m[3])
			pPrey = pPrey && (int)aUnits[i].nUnitId == m[3] ? pPrey : &aUnits[i];
		if ((int)pPrey->nUnitId != m[3])
			break;
	}
	const int nDX = pPrey ? pPrey->nX - p->nX : 0, nDY = pPrey ? pPrey->nY - p->nY : 0, nFar = pPrey ? nDX * nDX + nDY * nDY : 0;
	if (m[4] > 0)
		m[4]--;
	else if (pPrey && nFar <= 5) {
		gpSpells->SkillHit(pPrey->nUnitType, pPrey->nUnitId, 100);
		gpSpells->SkillMissile("d1s_serpent_bite", pPrey->nX, pPrey->nY, pPrey->nX, pPrey->nY);
		m[3] = (int)pPrey->nUnitId;
		m[4] = 14;   /* on past it, and round */
		if (++m[2] >= kSerpentBites) {
			gpSpells->MissileEnd();
			return;
		}
	}
	if (--m[5] > 0)
		return;
	m[5] = kSerpentStep;
	if (pPrey && nFar && m[4] <= 5) {   /* past what it has just bitten it goes straight on */
		const int nTurn = ((SerpentWay(nDX, nDY) - m[0] + 8) & 15) - 8, nMost = nFar < 64 ? 4 : 2;
		m[0] = (m[0] + (nTurn > nMost ? nMost : nTurn < -nMost ? -nMost : nTurn)) & 15;
	}
	static const int kWind[6] = { 0, 2, 2, 0, -2, -2 };
	const int nWind = kWind[m[1]++ % 6], nWay = (m[0] + (!pPrey || nFar > 30 ? nWind : nFar > 9 ? nWind / 2 : 0)) & 15;
	if (!m[6]) {
		m[6] = p->nX;
		m[7] = p->nY;
	}
	char szWay[32];
	snprintf(szWay, sizeof(szWay), "d1s_serpent_way%d", nWay);
	gpSpells->SkillMissile(szWay, m[6], m[7], m[6], m[7]);
	m[6] += kSerpentWays[nWay][0];
	m[7] += kSerpentWays[nWay][1];
	gpSpells->MissileTurn(m[6], m[7]);
}

/* The Warrior's Ricochet Shield (the design's own): his shield thrown at the cursor, on from each enemy it strikes to the one Chain Lightning
 * would go to, 3 of them and one more every four ranks, each struck as Smite strikes and 15 percent harder a rank, and back to him from
 * the last, from a wall or from the end of its way. While it is in the air (the state) he can't throw it again. The server flies it:
 * the throw, each hop and the way back are missiles of their own, sent to the clients */
struct ShieldFlight {
	int nLeft;        /* enemies it may still strike */
	bool bTurned;     /* the throw that ends now has struck one: it has gone on already */
	int nTargetType;  /* who the hop is for */
	unsigned int nTargetId;
};
static std::map<unsigned int, ShieldFlight> gShields;   /* by the thrower */

static void ShieldHome(int nX, int nY)
{
	gpSpells->SkillMissile("d1s_ricochet_back", nX, nY, nX, nY);
}
/* on from (nX, nY), where the last it struck stands: a hop to the next, over whoever is between, or home */
static void ShieldOn(ShieldFlight &f, int nX, int nY)
{
	int nToX, nToY;
	if (f.nLeft > 0 && gpSpells->SkillNextEnemy(nX, nY, 20, f.nTargetId, &f.nTargetType, &f.nTargetId, &nToX, &nToY))
		gpSpells->SkillMissile("d1s_ricochet_hop", nX, nY, nToX, nToY);
	else
		ShieldHome(nX, nY);
}
static void ShieldStrike(ShieldFlight &f, int nRank)
{
	const int nDamage = gpSpells->SkillShieldHit(f.nTargetType, f.nTargetId, 15 * nRank);
	f.nLeft--;
	char szLine[96];
	snprintf(szLine, sizeof(szLine), "Ricochet Shield: strikes %u for %d, %d more", f.nTargetId, nDamage, f.nLeft);
	gpSpells->Log(szLine);
}
int RicochetCast(const IblisSkillCast *p)
{
	if (gpSpells->nSize < (int)(offsetof(IblisEngine, SkillNextEnemy) + sizeof(void *)) || p->nCasterType != IBLIS_UNIT_PLAYER
	    || gpSpells->SkillStateLeft(p->nCasterType, p->nCasterId, "darkening_shieldthrown") > 0)
		return 0;
	gShields[p->nCasterId] = { 3 + p->nSkillLevel / 4, false, 0, 0 };
	gpSpells->SkillState(p->nCasterType, p->nCasterId, "darkening_shieldthrown", 250, 0, 0);
	Note(p, "throws his shield, for enemies", 3 + p->nSkillLevel / 4, 1);
	return gpSpells->SkillMissile("d1s_ricochet_out", p->nX, p->nY, p->nTargetX, p->nTargetY);
}
void RicochetHit(const IblisMissileHit *pHit)
{
	auto it = gShields.find(pHit->nOwnerId);
	if (it == gShields.end())
		return;
	ShieldFlight &f = it->second;
	f.nTargetType = pHit->nTargetType;
	f.nTargetId = pHit->nTargetId;
	f.bTurned = true;
	ShieldStrike(f, pHit->nSkillLevel);
	ShieldOn(f, pHit->nTargetX, pHit->nTargetY);
}
/* a hop: on the server after the one it is for, wherever he goes, and at him it strikes; a client flies its copy to where he stood */
void RicochetHop(const IblisMissile *p)
{
	int nX = p->nAimX, nY = p->nAimY;
	auto it = gShields.end();
	bool bThere = true;
	if (p->bServer) {
		it = gShields.find(p->nOwnerId);
		if (it == gShields.end()) {
			gpSpells->MissileEnd();
			return;
		}
		IblisFoundUnit aUnits[64];
		const int nFound = gpSpells->MissileFindUnits(30, 3, 1, aUnits, 64);
		int i = 0;
		while (i < nFound && (aUnits[i].nUnitId != it->second.nTargetId || aUnits[i].nUnitType != it->second.nTargetType))
			i++;
		bThere = i < nFound;   /* he has died meanwhile: on from here */
		if (bThere) {
			nX = aUnits[i].nX;
			nY = aUnits[i].nY;
		}
	}
	if (bThere && p->nAge < p->nFrames - 2 && (abs(nX - p->nX) > 1 || abs(nY - p->nY) > 1)) {
		gpSpells->MissileTurn(nX, nY);
		return;
	}
	if (p->bServer) {
		if (bThere)
			ShieldStrike(it->second, p->nSkillLevel);
		ShieldOn(it->second, p->nX, p->nY);
	}
	gpSpells->MissileEnd();
}
void RicochetStop(const IblisMissile *p)
{
	auto it = gShields.find(p->nOwnerId);
	if (!p->bServer || it == gShields.end())
		return;
	if (it->second.bTurned)
		it->second.bTurned = false;
	else
		ShieldHome(p->nX, p->nY);
}
/* the way out needs a missile.move behaviour for missile.stop to know it */
void RicochetFly(const IblisMissile *)
{
}
/* the way back, on each side: after him wherever he goes */
void RicochetBack(const IblisMissile *p)
{
	IblisFoundUnit aUnits[16];
	const int nFound = gpSpells->MissileFindUnits(60, 1, 0, aUnits, 16);
	for (int i = 0; i < nFound; i++) {
		if (aUnits[i].nUnitId != p->nOwnerId)
			continue;
		if (abs(aUnits[i].nX - p->nX) > 1 || abs(aUnits[i].nY - p->nY) > 1) {
			gpSpells->MissileTurn(aUnits[i].nX, aUnits[i].nY);
			return;
		}
		break;
	}
	if (p->bServer) {   /* in his hand, or he is gone */
		gShields.erase(p->nOwnerId);
		gpSpells->SkillState(p->nOwnerType, p->nOwnerId, "darkening_shieldthrown", 1, 0, 0);
	}
	gpSpells->MissileEnd();
}

/* MI_Rune: the first player or monster on the rune's square (a Diablo square is two sub-tiles: within one) sets off its
 * missile there, on each side (each side's own units), and the rune is gone. The fire rune's fireball and the light
 * rune's bolt go at whoever set it off; the nova rune's ring and the immolation rune's fireballs go all around */
void RuneWait(const IblisMissile *pMissile, const char *szSetsOff, int nRing)
{
	int nType, nX, nY;
	unsigned int nId;
	/* or an arrow of the Goat Volley of whoever laid it, sent on the way it flies (the design's, no spell of Diablo's) */
	if (gpSpells->MissileFindUnit(1, &nType, &nId, &nX, &nY))
		TrapSetOff(pMissile, nType, nId);
	else if (!gpSpells->MissileFindMissile("d1s_goat_multipleshotarrow", 1, &nX, &nY)
	    && !gpSpells->MissileFindMissile("d1s_goat_multipleshotbolt", 1, &nX, &nY))
		return;
	const int x = pMissile->nX, y = pMissile->nY;
	if (nRing) {
		for (int i = 0; i < nRing; i++) {   /* evenly round, 32 sub-tiles out */
			static const int kCos[16] = { 32, 30, 23, 12, 0, -12, -23, -30, -32, -30, -23, -12, 0, 12, 23, 30 };
			const int k = i * 16 / nRing, kSin = (k + 12) & 15;
			gpSpells->MissileSpawn(szSetsOff, x, y, x + kCos[k], y + kCos[kSin]);
		}
	} else {
		if (nX == x && nY == y)
			nX++;   /* on the rune itself: any way, it hits at once */
		gpSpells->MissileSpawn(szSetsOff, x, y, nX, nY);
	}
	gpSpells->MissileEnd();
}
void RuneOfFire(const IblisMissile *p) { RuneWait(p, "d1s_runeoffire_fireball", 0); }
void RuneOfLight(const IblisMissile *p) { RuneWait(p, "d1s_runeoflight_lightningbolt", 0); }
void RuneOfNova(const IblisMissile *p) { RuneWait(p, "d1s_runeofnova_nova", 32); }
void RuneOfImmolation(const IblisMissile *p) { RuneWait(p, "d1s_runeofimmolation_fireball", 16); }

/* Blood Star (AddFlare): its caster pays 5 life (320) as it leaves, on the server. With Bloodmail, a unique of the classes as
 * Diablo II classes (darkening_uniques.cpp), it parts in two, some 16 degrees between them, for 2 life */
void BloodStar(const IblisMissile *pMissile)
{
	if (!pMissile->bFirst)
		return;
	const bool bTwo = DarkeningStarIsBloodmail();
	if (pMissile->bServer)
		gpSpells->SkillLifeCost(bTwo ? 2 : 5);
	const int nX = pMissile->nAimX - pMissile->nX, nY = pMissile->nAimY - pMissile->nY;
	if (!bTwo || (!nX && !nY))
		return;
	/* the aim turned 8 degrees each way, eight times as far, for whole sub-tiles */
	const int cx = pMissile->nX + 8 * nX, cy = pMissile->nY + 8 * nY, sx = -nY * 8 * 14 / 100, sy = nX * 8 * 14 / 100;
	gpSpells->MissileTurn(cx + sx, cy + sy);
	gpSpells->MissileSpawn("d1s_bloodstar_second", pMissile->nX, pMissile->nY, cx - sx, cy - sy);
}

/* Diablo's Guardian (MI_Guardian, Sentfire): every 16 ticks it fires a firebolt at the nearest monster within 23
 * squares (Diablo's also needs a clear line; here a wall takes the bolt), on each side */
void Guardian(const IblisMissile *pMissile)
{
	/* AddGuardian: it stands (spell level + character level / 2) x 16 ticks, at most 30 x 16, at least 30 */
	if (pMissile->nSize >= (int)(offsetof(IblisMissile, nOwnerLevel) + sizeof(int)) && pMissile->nOwnerLevel > 0) {
		int nTicks = pMissile->nSkillLevel + (pMissile->nOwnerLevel >> 1);
		if (nTicks > 30)
			nTicks = 30;
		nTicks <<= 4;
		if (nTicks < 30)
			nTicks = 30;
		if (pMissile->nAge >= nTicks * 25 / 20) {
			gpSpells->MissileEnd();
			return;
		}
	}
	if (pMissile->nAge % 20 != 10)   /* 16 ticks; the first a little after it stands */
		return;
	IblisFoundUnit tUnit;
	if (gpSpells->MissileFindUnits(46, 2, 1, &tUnit, 1) == 1)
		gpSpells->MissileSpawn("d1s_guardian_firebolt", pMissile->nX, pMissile->nY, tUnit.nX, tUnit.nY);
}

/* The stone rune (MIS_STONE at the rune, AddStone): a monster on it (not a player, who only sets it off) is turned
 * to stone as Stone Curse does it, for (spell level + 6) x 16 ticks, at most 240, on the server */
void RuneOfStone(const IblisMissile *pMissile)
{
	int nType, nX, nY;
	unsigned int nId;
	if (!gpSpells->MissileFindUnit(1, &nType, &nId, &nX, &nY))
		return;
	if (pMissile->bServer && nType == IBLIS_UNIT_MONSTER) {
		int nTicks = pMissile->nSkillLevel + 6;
		if (nTicks > 15)
			nTicks = 15;
		gpSpells->SkillState(nType, nId, "stunned", (nTicks << 4) * 25 / 20, 0, 0);
		TrapSetOff(pMissile, nType, nId);
	}
	gpSpells->MissileEnd();
}

/* Bone Spirit (MI_Bonespirit, MonsterMHit): it flies to the point cast at, then turns once at the nearest monster
 * within 19 squares (FindClosest; here the nearest player or monster other than its owner, 38 sub-tiles). The first
 * monster other than its owner it comes within a sub-tile of takes a third of its life, as magic (it never kills: a
 * third of 1 is nothing), and the spirit bursts, on each side (the life is the server's; a client only draws the
 * burst). Memory 0: it has turned. */
void BoneSpirit(const IblisMissile *pMissile)
{
	int nType, nX, nY;
	unsigned int nId;
	int *m = pMissile->pMemory;
	if (pMissile->bFirst && pMissile->bServer)
		gpSpells->SkillLifeCost(6);   /* AddBoneSpirit: 384 = 6 life */
	const int dx = pMissile->nX - pMissile->nAimX, dy = pMissile->nY - pMissile->nAimY;
	if (!m[0] && dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1) {
		m[0] = 1;
		if (gpSpells->MissileFindUnit(38, &nType, &nId, &nX, &nY) && !(nType == pMissile->nOwnerType && nId == pMissile->nOwnerId)
		    && (nX != pMissile->nX || nY != pMissile->nY))
			gpSpells->MissileTurn(nX, nY);
	}
	if (!gpSpells->MissileFindUnit(1, &nType, &nId, &nX, &nY) || nType != IBLIS_UNIT_MONSTER
	    || (nType == pMissile->nOwnerType && nId == pMissile->nOwnerId))
		return;
	int nLife = 0;
	if (pMissile->bServer && gpSpells->SkillUnitLife(nType, nId, &nLife, 0) && nLife / 3 > 0)
		gpSpells->SkillDamage(nType, nId, nLife / 3, "mag");
	gpSpells->MissileSpawn("d1s_bonespirit_bonespiritexplode", pMissile->nX, pMissile->nY, pMissile->nX, pMissile->nY);
	gpSpells->MissileEnd();
}

/* Reading a spellbook (version 1.0, the Diablo way): the spell the book names is learnt at level 1, or raised by 1 up
 * to Diablo's 15, and the book goes. Only the Darkening's four read books (owner, 2026-12-06): another class, or a
 * spell at 15 already, or a reader short of the book's Magic (BookNeed, shown on its tooltip), keeps the book. */
/* Diablo's Magic to learn a spell from its book (spelldata's sMinInt, skills.darkening.txt d1MinMagic), by
 * skills.txt name without the "darkening:" prefix; read once from the pack */
/* a column of the pack's skills.darkening.txt (the Darkening's design of Diablo's spells), by skill name without the
 * "darkening:" prefix, lower case; read once */
const std::string &SkillInfo(const char *szSkill, const char *szColumn)
{
	static std::map<std::string, std::map<std::string, std::string>> tRows;
	static bool bRead;
	static const std::string sNone;
	static std::mutex tLock;   /* read once, by whichever thread asks first: the server's or the client's (a staff's
	                              requirement is asked on both, Iblis-Engine 0357) */
	std::lock_guard<std::mutex> tGuard(tLock);
	if (!bRead) {
		bRead = true;
		unsigned int nSize = 0;
		const char *pText = (const char *)gpSpells->ReadFile("data\\darkening\\excel\\skills.darkening.txt", &nSize);
		std::string sText(pText ? pText : "", pText ? nSize : 0);
		std::vector<std::string> tHead;
		size_t nAt = 0;
		for (int nRow = 0; nAt < sText.size(); ++nRow) {
			size_t nEnd = sText.find('\n', nAt);
			if (nEnd == std::string::npos)
				nEnd = sText.size();
			std::string sLine = sText.substr(nAt, nEnd - nAt);
			nAt = nEnd + 1;
			if (!sLine.empty() && sLine.back() == '\r')
				sLine.pop_back();
			std::vector<std::string> tCells;
			for (size_t nFrom = 0;;) {
				size_t nTab = sLine.find('\t', nFrom);
				tCells.push_back(sLine.substr(nFrom, nTab == std::string::npos ? std::string::npos : nTab - nFrom));
				if (nTab == std::string::npos)
					break;
				nFrom = nTab + 1;
			}
			if (nRow == 0) {
				tHead = tCells;
				continue;
			}
			if (tCells.empty() || tHead.empty())
				continue;
			std::string sName = tCells[0];
			for (char &c : sName)
				c = (char)tolower((unsigned char)c);
			auto &tRow = tRows[sName];
			for (size_t i = 0; i < tCells.size() && i < tHead.size(); ++i)
				tRow[tHead[i]] = tCells[i];
		}
	}
	std::string sName = szSkill ? szSkill : "";
	if (sName.compare(0, 10, "darkening:") == 0)
		sName = sName.substr(10);
	for (char &c : sName)
		c = (char)tolower((unsigned char)c);
	auto it = tRows.find(sName);
	if (it == tRows.end())
		return sNone;
	auto jt = it->second.find(szColumn);
	return jt == it->second.end() ? sNone : jt->second;
}

/* Diablo's Magic to learn a spell from its book (spelldata's sMinInt, d1MinMagic) */
int BookMagic(const char *szSkill)
{
	return atoi(SkillInfo(szSkill, "d1MinMagic").c_str());
}

/* the Rogue's Trap Disarm, as Diablo's (TryDisarm): cast at a chest, a door or another object (Telekinesis's targeting).
 * A Darkening level's object is Diablo's own, kept by darkening_native.cpp (DarkeningTryDisarm, with the cast's game
 * seed and level origin, Iblis-Engine 0354): its trap and the wall traps watching it, as Diablo's. Anything else is
 * Diablo II's object, whose trap Diablo II keeps: rnd(100) <= 2 x Dexterity - 5 x the dungeon level clears it, the
 * dungeon level taken back from the area's monster level through the Darkening's level map (rules/monsters.json:
 * from + (d1 - 1) x per_level), at least 1. The roll is the caster's (Diablo: random_(154, 100)). */
constexpr int kTargetObject = 2;
bool HasItemTargeting();
extern "C" int DarkeningTryDisarm(int nLevelId, unsigned int nGameSeed, int nDifficulty, int nX, int nY, int nDexterity, int nRoll,
    int *pnChance, int *pnDlvl);

int TrapDisarm(const IblisSkillCast *pCast)
{
	if (!HasItemTargeting() || pCast->nTargetType != kTargetObject)
		return 0;
	char szLine[200];
	if (pCast->nSize >= (int)(offsetof(IblisSkillCast, nOriginY) + sizeof(int))) {
		const int nRoll = gpSpells->SkillRandom(100);
		int nChance = 0, nDlvl = 0;
		const int nX = (pCast->nTargetX - pCast->nOriginX) >> 1, nY = (pCast->nTargetY - pCast->nOriginY) >> 1;
		const int nResult = DarkeningTryDisarm(pCast->nLevelId, pCast->nGameSeed, pCast->nDifficulty, nX, nY, pCast->nDexterity, nRoll,
		    &nChance, &nDlvl);
		if (nResult >= 0) {
			snprintf(szLine, sizeof(szLine), "Trap Disarm: Diablo's object at %d,%d, dungeon level %d, Dexterity %d: %s (rolled %d against %d)",
			    nX, nY, nDlvl, pCast->nDexterity, nResult == 0 ? "not trapped" : nResult == 1 ? "disarmed" : "failed", nRoll, nChance);
			gpSpells->Log(szLine);
			if (nResult == 1)
				TrapPoint();
			return nResult == 1 ? 1 : 0;
		}
	}
	const int nTrap = gpSpells->SkillObjectTrap(pCast->nTargetId);
	if (nTrap <= 0)
		return 0;
	static const double kFrom[3] = { 11, 40, 75 }, kPer[3] = { 0.62, 0.65, 0.36 };
	const int nDifficulty = pCast->nDifficulty >= 0 && pCast->nDifficulty < 3 ? pCast->nDifficulty : 0;
	int nLevel = 1 + (int)((gpSpells->SkillAreaLevel() - kFrom[nDifficulty]) / kPer[nDifficulty]);
	nLevel = nLevel < 1 ? 1 : nLevel > 24 ? 24 : nLevel;
	const int nChance = 2 * pCast->nDexterity - 5 * nLevel;
	const int nRoll = gpSpells->SkillRandom(100);
	const bool bDisarmed = nRoll <= nChance;
	if (bDisarmed)
		gpSpells->SkillObjectSetTrap(pCast->nTargetId, 0);
	snprintf(szLine, sizeof(szLine), "Trap Disarm: object %u, trap %d, dungeon level %d, Dexterity %d: rolled %d against %d, %s (trap now %d)",
	    pCast->nTargetId, nTrap, nLevel, pCast->nDexterity, nRoll, nChance, bDisarmed ? "disarmed" : "failed",
	    gpSpells->SkillObjectTrap(pCast->nTargetId));
	gpSpells->Log(szLine);
	if (bDisarmed)
		TrapPoint();
	return bDisarmed ? 1 : 0;
}

/* the Monk's Search (Hellfire's AddSearch): for 2 x character level + 10 x spell level + 245 of Diablo's frames (20 a
 * second) the items on the ground show on the automap; a cast while it lasts adds its time to what is left, as
 * Hellfire's does (Iblis-Engine's SkillStateLeft) */
int Search(const IblisSkillCast *pCast)
{
	const int nLevel = pCast->nSkillLevel > 0 ? pCast->nSkillLevel : 1;
	int nFrames = (2 * pCast->nCharLevel + 10 * nLevel + 245) * 25 / 20;
	if (HasItemTargeting() && gpSpells->nSize >= (int)sizeof(IblisEngine))
		nFrames += gpSpells->SkillStateLeft(pCast->nCasterType, pCast->nCasterId, "darkening_search");
	const int nDone = gpSpells->SkillState(pCast->nCasterType, pCast->nCasterId, "darkening_search", nFrames, 0, 0);
	char szLine[100];
	snprintf(szLine, sizeof(szLine), "Search (level %d, character level %d): %d frames, the time left included", nLevel, pCast->nCharLevel, nFrames);
	gpSpells->Log(szLine);
	return nDone;
}

/* ---- the classes' own skills that work on an item (Iblis-Engine's SkillTargetItem): the first cast shows the item
 * cursor, the second runs on the item the player clicks ---- */
constexpr int kStatDurability = 72, kStatMaxDurability = 73, kStatChargedSkill = 204;
constexpr int kTargetItem = 4;

bool HasItemTargeting()
{
	return gpSpells->nSize >= (int)sizeof(IblisEngine);
}

/* the Warrior's Item Repair, as Diablo's RepairItem (player level lvl): repaired by lvl + rnd(lvl) at a time, each
 * time losing a (lvl + 9)th of its most durability, at least 1, until it would be whole; Diablo destroys an item
 * whose most durability reaches 0, here it stops at 1 */
int ItemRepair(const IblisSkillCast *pCast)
{
	if (!HasItemTargeting())
		return 0;
	if (pCast->nTargetType != kTargetItem)
		return gpSpells->SkillTargetItem(1);   /* the repair hammer */
	const int nDurability = gpSpells->SkillItemStat(kStatDurability, 0);
	int nMax = gpSpells->SkillItemStat(kStatMaxDurability, 0);
	if (nMax <= 0 || nDurability >= nMax)
		return 0;
	const int nLevel = pCast->nCharLevel > 0 ? pCast->nCharLevel : 1;
	int nRepair = 0;
	do {
		nRepair += nLevel + gpSpells->SkillRandom(nLevel);
		const int nLoss = nMax / (nLevel + 9);
		nMax -= nLoss > 1 ? nLoss : 1;
		if (nMax <= 0) {
			/* Diablo's DoRepair: the item is gone when its most durability reaches 0 (Iblis Engine 0069); an older
			 * engine without the call keeps it at 1 */
			if (gpSpells->nSize >= (int)sizeof(IblisEngine) && gpSpells->SkillDestroyItem()) {
				gpSpells->Log("Item Repair: the item's most durability reached 0, and it fell apart");
				return 1;
			}
			nMax = 1;
			break;
		}
	} while (nRepair + nDurability < nMax);
	const int nNew = nDurability + nRepair < nMax ? nDurability + nRepair : nMax;
	gpSpells->SkillSetItemStat(kStatMaxDurability, 0, nMax);
	gpSpells->SkillSetItemStat(kStatDurability, 0, nNew);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "Item Repair (level %d): durability %d to %d, most durability now %d", nLevel, nDurability, nNew, nMax);
	gpSpells->Log(szLine);
	return 1;
}

/* the charged spell's Diablo book level, by its skills.txt id (1 when it has none) */
int ChargeBookLevel(int nSkillId)
{
	static std::map<int, int> tLevels;
	auto it = tLevels.find(nSkillId);
	if (it != tLevels.end())
		return it->second;
	int nLevel = 1;
	/* look the id up among the Darkening's spells */
	static std::vector<std::string> tNames;
	if (tNames.empty()) {
		unsigned int nSize = 0;
		const char *pText = (const char *)gpSpells->ReadFile("data\\darkening\\excel\\skills.darkening.txt", &nSize);
		std::string sText(pText ? pText : "", pText ? nSize : 0);
		size_t nAt = sText.find('\n');
		while (nAt != std::string::npos && nAt + 1 < sText.size()) {
			size_t nTab = sText.find('\t', nAt + 1);
			size_t nEnd = sText.find('\n', nAt + 1);
			if (nTab != std::string::npos && (nEnd == std::string::npos || nTab < nEnd))
				tNames.push_back(sText.substr(nAt + 1, nTab - nAt - 1));
			nAt = nEnd;
		}
	}
	for (const std::string &sName : tNames) {
		if (gpSpells->SkillIdByName(("darkening:" + sName).c_str()) == nSkillId) {
			const int nBook = atoi(SkillInfo(sName.c_str(), "d1BookLevel").c_str());
			nLevel = nBook > 0 ? nBook : 1;
			break;
		}
	}
	tLevels[nSkillId] = nLevel;
	return nLevel;
}

/* the Sorcerer's Staff Recharge, as Diablo's RechargeItem: each charged spell (Diablo's staves carry one) gains
 * rnd(player level / its book level) + 1 charges at a time, each time losing one most charge, until it would be full */
int StaffRecharge(const IblisSkillCast *pCast)
{
	if (!HasItemTargeting())
		return 0;
	if (pCast->nTargetType != kTargetItem)
		return gpSpells->SkillTargetItem(1);
	int anLayers[8], anValues[8];
	const int nCount = gpSpells->SkillItemStats(kStatChargedSkill, anLayers, anValues, 8);
	int bDone = 0;
	for (int i = 0; i < nCount; ++i) {
		int nCharges = anValues[i] & 0xFF, nMax = (anValues[i] >> 8) & 0xFF;
		if (nCharges >= nMax)
			continue;
		const int nSkillId = anLayers[i] >> 6;
		const int nPer = (pCast->nCharLevel > 0 ? pCast->nCharLevel : 1) / ChargeBookLevel(nSkillId);
		const int nStep = (nPer > 0 ? gpSpells->SkillRandom(nPer) : 0) + 1;
		const int nBefore = nCharges;
		do {
			if (--nMax <= 0) {
				nMax = 0;
				break;
			}
			nCharges += nStep;
		} while (nCharges < nMax);
		if (nCharges > nMax)
			nCharges = nMax;
		gpSpells->SkillSetItemStat(kStatChargedSkill, anLayers[i], nCharges | (nMax << 8));
		char szLine[120];
		snprintf(szLine, sizeof(szLine), "Staff Recharge: skill %d charges %d to %d, most charges now %d", nSkillId, nBefore, nCharges, nMax);
		gpSpells->Log(szLine);
		bDone = 1;
	}
	return bDone;
}

/* Diablo's potions (devilution items.cpp UseItem: IMISC_HEAL, IMISC_FULLHEAL, IMISC_MANA, IMISC_FULLMANA, IMISC_REJUV,
 * IMISC_FULLREJUV): healed at once, not over time as Diablo II's are. A potion gives a quarter of the most, half of it
 * more or less (j / 2 + a roll below j, j a quarter of the most), twice that for a Warrior's life and a Sorcerer's mana,
 * half as much again for a Rogue or a Monk (a Rejuvenation's only for a Rogue, as Hellfire has it); a Full one fills it.
 * Diablo II's classes drink them without a class's share. */
enum { POTION_LIFE = 1, POTION_MANA = 2, POTION_FULL = 4, POTION_REJUV = 8 };
static const struct { const char *szCode; int nKind; } kPotions[] = {
	{ "d18", POTION_LIFE }, { "d4d", POTION_LIFE }, { "d1d", POTION_LIFE | POTION_FULL }, { "d4e", POTION_LIFE | POTION_FULL },
	{ "d19", POTION_MANA }, { "d4f", POTION_MANA }, { "d1e", POTION_MANA | POTION_FULL }, { "d50", POTION_MANA | POTION_FULL },
	{ "d51", POTION_LIFE | POTION_MANA | POTION_REJUV }, { "d52", POTION_LIFE | POTION_MANA | POTION_FULL },
	{ "dap", POTION_LIFE | POTION_MANA | POTION_FULL },   /* Adria's Potion, The Darkening 2's (errands.h) */
};

static int PotionRoll(int nRange)
{
	static unsigned int nSeed = 0x2F6E2B1u;   /* the potion's own roll: an item.use has no game seed to draw from */
	nSeed = nSeed * 1103515245u + 12345u;
	return nRange > 0 ? (int)((nSeed >> 8) % (unsigned int)nRange) : 0;
}

static int PotionAmount(int nMost, bool bDouble, bool bHalfMore)
{
	const int j = nMost >> 2;   /* Diablo: _pMaxHP >> 8 of a value kept in 64ths */
	int l = (j >> 1) + PotionRoll(j);
	if (bDouble)
		l <<= 1;
	if (bHalfMore)
		l += l >> 1;
	return l;
}

int DrinkPotion(const IblisItemUse *pUse)
{
	if (gpSpells->nSize < (int)sizeof(IblisEngine))
		return 0;   /* an engine without ItemUserHeal (Iblis-Engine 0095): Diablo II's use, which heals nothing */
	int nKind = 0;
	for (const auto &t : kPotions)
		if (strcmp(pUse->szCode, t.szCode) == 0)
			nKind = t.nKind;
	if (!nKind)
		return 0;
	int nLife = 0, nMostLife = 0, nMana = 0, nMostMana = 0;
	if (!gpSpells->ItemUserLife(&nLife, &nMostLife, &nMana, &nMostMana))
		return 0;
	const char *szClass = pUse->szUserClass;
	const bool bWarrior = strcmp(szClass, "dwr") == 0, bSorcerer = strcmp(szClass, "dsr") == 0;
	const bool bRogue = strcmp(szClass, "drg") == 0, bMonk = strcmp(szClass, "dmk") == 0;
	const bool bHalfMore = bRogue || (bMonk && !(nKind & POTION_REJUV));
	int nAddLife = 0, nAddMana = 0;
	if (nKind & POTION_LIFE)
		nAddLife = (nKind & POTION_FULL) ? nMostLife : PotionAmount(nMostLife, bWarrior, bHalfMore);
	if (nKind & POTION_MANA)
		nAddMana = (nKind & POTION_FULL) ? nMostMana : PotionAmount(nMostMana, bSorcerer, bHalfMore);
	/* two uniques of the classes as Diablo II classes: Bloodmail halves the life a potion gives, and with the Heartsblood Pendant
	 * one in five gives all of it */
	if (nAddLife && DarkeningWearsUnique("Heartsblood Pendant") && PotionRoll(100) < 20)
		nAddLife = nMostLife;
	if (nAddLife && DarkeningWearsUnique("Bloodmail"))
		nAddLife /= 2;
	gpSpells->ItemUserHeal(nAddLife, nAddMana);
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "a %s drank %s: life %d/%d +%d, mana %d/%d +%d", szClass, pUse->szCode, nLife,
	    nMostLife, nAddLife, nMana, nMostMana, nAddMana);
	gpSpells->Log(szLine);
	return 1;   /* used up */
}

int BookNeed(const char *szSkill, int nLevel);
int ReadBook(const IblisItemUse *pUse)
{
	static const char *const kReaders[] = { "dwr", "drg", "dsr", "dmk" };
	bool bReader = false;
	for (const char *sz : kReaders)
		bReader |= strcmp(pUse->szUserClass, sz) == 0;
	if (!bReader || pUse->nSkillId < 0)
		return 2;
	const int nLevel = gpSpells->ItemUserSkillLevel(pUse->nSkillId);
	if (nLevel >= 15)
		return 2;
	/* Diablo's requirement grows a fifth for each level the reader has (CalcPlrBookVals), to at most 255 */
	if (pUse->nSize >= (int)sizeof(IblisItemUse) && gpSpells->nSize >= (int)sizeof(IblisEngine)) {
		const int nNeed = BookNeed(pUse->szSkill, nLevel);
		const int nMagic = gpSpells->ItemUserStat(1);   /* energy: the Darkening classes' Magic */
		if (nMagic < nNeed) {
			char szLine[120];
			snprintf(szLine, sizeof(szLine), "a %s can't read a book of %s: Magic %d, needs %d", pUse->szUserClass,
			    pUse->szSkill, nMagic, nNeed);
			gpSpells->Log(szLine);
			return 2;
		}
	}
	if (!gpSpells->ItemUserSetSkill(pUse->nSkillId, nLevel + 1))
		return 2;
	char szLine[120];
	snprintf(szLine, sizeof(szLine), "a %s reads a book (item level %d): skill %d to level %d", pUse->szUserClass,
	    pUse->nItemLevel, pUse->nSkillId, nLevel + 1);
	gpSpells->Log(szLine);
	return 1;
}

/* the Magic a book asks of its reader now: Diablo's sMinInt, grown a fifth for each level the reader has (CalcPlrBookVals),
 * to at most 255 */
int BookNeed(const char *szSkill, int nLevel)
{
	int nNeed = BookMagic(szSkill);
	for (int i = 0; i < nLevel && nNeed < 255; ++i)
		nNeed = nNeed + 20 * nNeed / 100 > 255 ? 255 : nNeed + 20 * nNeed / 100;
	return nNeed;
}

/* "Required Magic" on a book's tooltip (Diablo's "Required: N Mag"), red when the reader's Magic is below it: the
 * item.requirement behaviour (Iblis Engine 0066). Only for the four readers; a spell at 15 asks nothing */
int BookRequirement(IblisItemRequirement *pReq)
{
	static const char *const kReaders[] = { "dwr", "drg", "dsr", "dmk" };
	bool bReader = false;
	for (const char *sz : kReaders)
		bReader |= strcmp(pReq->szUserClass, sz) == 0;
	if (!bReader || pReq->nSkillId < 0 || pReq->nSkillLevel >= 15)
		return 0;
	pReq->nStat = 1;   /* energy: the Darkening classes' Magic */
	pReq->nValue = BookNeed(pReq->szSkill, pReq->nSkillLevel);
	snprintf(pReq->szLabel, sizeof(pReq->szLabel), "Required Magic");
	return pReq->nValue > 0;
}

/* a Hellfire rune's Magic (its item's iMinMag, misc.darkening.txt d1ReqMag), shown on its tooltip */
int RuneRequirement(IblisItemRequirement *pReq)
{
	static const struct { const char *szCode; int nMagic; } kRunes[] = {
		{ "da1", 0 }, { "da2", 13 }, { "da3", 42 }, { "da4", 42 }, { "da5", 25 } };
	for (const auto &t : kRunes)
		if (strcmp(pReq->szCode, t.szCode) == 0 && t.nMagic > 0) {
			pReq->nStat = 1;
			pReq->nValue = t.nMagic;
			snprintf(pReq->szLabel, sizeof(pReq->szLabel), "Required Magic");
			return 1;
		}
	return 0;
}

/* a staff's Magic (Diablo's _iMinMag, set by GetStaffSpell to the spell's sMinInt: d1MinMagic), for its charged
 * spell, enforced as Diablo's _iStatFlag is (Iblis-Engine 0357): below it, the staff can't be wielded and gives nothing,
 * whatever the class. A staff with no spell asks nothing, as Diablo's */
int StaffRequirement(IblisItemRequirement *pReq)
{
	if (pReq->nSize < (int)(offsetof(IblisItemRequirement, bEnforced) + sizeof(int)) || !pReq->szChargedSkill
	    || strncmp(pReq->szChargedSkill, "darkening:", 10) != 0)
		return 0;
	const int nMagic = BookMagic(pReq->szChargedSkill);
	if (nMagic <= 0)
		return 0;
	pReq->nStat = 1;   /* energy: the Darkening's Magic */
	pReq->nValue = nMagic;
	pReq->bEnforced = 1;
	snprintf(pReq->szLabel, sizeof(pReq->szLabel), "Required Magic");
	return 1;
}

/* Diablo's damage for a spell's hit, from the caster (Iblis-Engine 0313 skill.damage; devilution missiles.cpp, the
 * Add and MI functions of each spell's missile, Hellfire 1.01): whole points, as a range, the game picking the hit's
 * damage between them. sl is the spell level with items' bonuses (_mispllvl), mag the Magic (Diablo II's Energy). */
static int Grow(int x, int sl)   /* Diablo's eighth more for each spell level, rounded down each time */
{
	for (int k = 0; k < sl; ++k)
		x += x >> 3;
	return x;
}

/* Diablo's random number generator (devilution engine.cpp GetRndSeed and random_): the seed's next step, its absolute
 * value, the top half for a small range. */
static int D1Random(unsigned int &nSeed, int v)
{
	if (v <= 0)
		return 0;
	nSeed = 0x015A4E35u * nSeed + 1;
	int s = (int)nSeed;
	if (s < 0 && s != (int)0x80000000)
		s = -s;
	if (v < 0xFFFF)
		return (s >> 16) % v;
	return s % v;
}

/* one missile's damage, rolled as Diablo rolls it (Iblis-Engine 0314: the server asks once a missile); -1 for a spell
 * with no roll here */
static int SpellRoll(const std::string &sName, int clvl, int sl, int mag, unsigned int nSeed)
{
	if (sName == "firebolt")
		return D1Random(nSeed, 10) + (mag >> 3) + sl + 1;
	if (sName == "fireball" || sName == "elemental" || sName == "immolation") {
		int d = D1Random(nSeed, 10);
		d = 2 * (clvl + d + D1Random(nSeed, 10)) + 4;
		return Grow(d, sl);
	}
	if (sName == "holy bolt")
		return D1Random(nSeed, 10) + clvl + 9;
	if (sName == "charged bolt")
		return D1Random(nSeed, mag >> 2) + 1;
	if (sName == "lightning" || sName == "chain lightning") {
		int d = D1Random(nSeed, 2);
		return d + D1Random(nSeed, clvl) + 2;
	}
	if (sName == "nova") {
		int d = 0;
		for (int k = 0; k < 5; ++k)
			d += D1Random(nSeed, 6);
		return Grow((d + clvl + 5) >> 1, sl);
	}
	if (sName == "flash") {
		int d = 0;
		for (int k = 0; k <= clvl; ++k)
			d += D1Random(nSeed, 20) + 1;
		d = Grow(d, sl);
		return d + (d >> 1);
	}
	return -1;
}

static int SpellDamage(IblisSkillDamage *pDamage)
{
	if (Strength().bOn && pDamage->nCasterType != IBLIS_UNIT_MONSTER)
		return 0;   /* Diablo II's strength: the spell's own row in skills.txt */
	std::string sName = pDamage->szSkill ? pDamage->szSkill : "";
	for (char &c : sName)
		c = (char)tolower((unsigned char)c);
	if (sName.compare(0, 10, "darkening:") == 0)
		sName = sName.substr(10);
	if (sName.compare(0, 10, "scroll of ") == 0)
		sName = sName.substr(10);
	const int clvl = pDamage->nCharLevel > 0 ? pDamage->nCharLevel : 1;
	/* a trap's or a Hellfire shrine's missile (Iblis-Engine 0330's trap monster: no Darkening monster casts these)
	 * has no spell level, as Diablo's AddMissile with spllvl 0 */
	const int sl = pDamage->nCasterType == IBLIS_UNIT_MONSTER ? 0 : pDamage->nSkillLevel > 0 ? pDamage->nSkillLevel : 0;
	const int mag = pDamage->nEnergy > 0 ? pDamage->nEnergy : 0;
	int lo, hi;
	if (pDamage->nCasterType == IBLIS_UNIT_MONSTER && (sName == "firebolt" || sName == "lightning" || sName == "nova")) {
		/* a trap's (darkening_native.cpp FireTrap: Iblis-Engine 0330's trap monster, its level Diablo's dungeon
		 * level; no Darkening monster casts these), devilution missiles.cpp's trap branches: AddFirebolt
		 * currlevel + random(2 x currlevel) whole points; MI_Lightctrl random(currlevel) + 2 x currlevel in 64ths (not
		 * shifted, as a player's is: a trap's lightning barely hurts); AddNova currlevel / 2 + three rolls of 0-2 */
		int nLo, nHi, nRoll = -1;
		const bool bRoll = pDamage->nSize >= (int)sizeof(IblisSkillDamage) && pDamage->bRoll;
		unsigned int nSeed = sName == "nova" ? (bRoll ? pDamage->nCastSeed : 0) : (bRoll ? pDamage->nRollSeed : 0);
		if (sName == "firebolt") {
			nLo = clvl << 8;
			nHi = (3 * clvl - 1) << 8;
			if (bRoll)
				nRoll = (clvl + D1Random(nSeed, 2 * clvl)) << 8;
		} else if (sName == "lightning") {
			nLo = 2 * clvl * 4;
			nHi = (3 * clvl - 1) * 4;
			if (bRoll)
				nRoll = (D1Random(nSeed, clvl) + 2 * clvl) * 4;
		} else {
			nLo = (clvl >> 1) << 8;
			nHi = ((clvl >> 1) + 6) << 8;
			if (bRoll) {
				int d = clvl >> 1;
				for (int k = 0; k < 3; ++k)
					d += D1Random(nSeed, 3);
				nRoll = d << 8;
			}
		}
		pDamage->nMin = nRoll >= 0 ? nRoll : nLo;
		pDamage->nMax = nRoll >= 0 ? nRoll : (nHi > nLo ? nHi : nLo);
		return 1;
	}
	if (sName == "guardian")   /* its bolts are Fire Bolt's (Sentfire, MI_Firebolt), at the Guardian's level here */
		sName = "firebolt";
	if (sName == "firebolt") {   /* MI_Firebolt: random(10) + Magic / 8 + spell level + 1 */
		lo = (mag >> 3) + sl + 1;
		hi = lo + 9;
	} else if (sName == "fireball" || sName == "elemental" || sName == "immolation") {
		/* AddFireball, AddElement, Hellfire's fire nova balls: 2 x (clvl + 2 rolls of 0-9) + 4, an eighth more a level */
		lo = Grow(2 * clvl + 4, sl);
		hi = Grow(2 * clvl + 40, sl);
	} else if (sName == "holy bolt") {   /* AddHbolt: random(10) + clvl + 9 */
		lo = clvl + 9;
		hi = clvl + 18;
	} else if (sName == "charged bolt") {   /* AddCbolt: random(Magic / 4) + 1 each spark */
		lo = 1;
		hi = (mag >> 2) > 1 ? (mag >> 2) : 1;
	} else if (sName == "lightning" || sName == "chain lightning") {
		/* MI_Lightctrl, each bolt of either: random(2) + random(clvl) + 2 */
		lo = 2;
		hi = clvl + 2;
	} else if (sName == "nova") {   /* AddNova: (5 rolls of 0-5 + clvl + 5) / 2, an eighth more a level, each ball */
		lo = Grow((clvl + 5) >> 1, sl);
		hi = Grow((clvl + 30) >> 1, sl);
	} else if (sName == "flash") {
		/* AddFlash: clvl + 1 rolls of 1-20, an eighth more a level, then half again */
		lo = Grow(clvl + 1, sl);
		lo += lo >> 1;
		hi = Grow(20 * (clvl + 1), sl);
		hi += hi >> 1;
	} else if (sName == "blood star") {   /* Hellfire's MI_Flare: 3 x spell level - Magic / 8 + Magic / 2 */
		lo = hi = 3 * sl - (mag >> 3) + (mag >> 1);
	} else if (sName == "fire wall" || sName == "ring of fire" || sName == "lightning wall") {
		/* walls: Diablo hurts whatever stands in a flame every tick (20 a second) by its _midam in 64ths, Diablo II's
		 * flame every frame (25 a second): 256ths a frame = 64ths a tick x 16 / 5. Hellfire 1.01's AddFirewall loses
		 * its dice to a missing parenthesis (devilution's BUGFIX note) and gives clvl x 8 a tick, which Ring of Fire's
		 * flames (MIS_FIREWALL) take too: kept as Hellfire has it (owner, 2026-12-10). Lightning Wall
		 * (mi_lightning_wall) rolls 16 x (2 rolls of 0-9 + clvl + 2) once a cast for every flame. */
		int nLo, nHi;
		if (sName == "lightning wall") {
			nLo = 16 * (clvl + 2) * 16 / 5;
			nHi = 16 * (clvl + 20) * 16 / 5;
			if (pDamage->nSize >= (int)sizeof(IblisSkillDamage) && pDamage->bRoll) {
				unsigned int nSeed = pDamage->nCastSeed;
				int d = D1Random(nSeed, 10);
				d += D1Random(nSeed, 10);
				nLo = nHi = 16 * (d + clvl + 2) * 16 / 5;
			}
		} else {
			nLo = nHi = clvl * 8 * 16 / 5;
		}
		pDamage->nMin = nLo;
		pDamage->nMax = nHi;
		return 1;
	} else if (sName == "inferno" || sName == "flame wave") {
		/* still or rolling flames burning every tick, on Diablo II's per-frame fire (256ths a frame = 64ths a tick x
		 * 16 / 5): Inferno's (AddFlame) i = random(clvl) + random(2), 8 i + 16 and half again, in 64ths; Flame Wave's
		 * (AddFiremove) random(10) + clvl + 1 whole points. Each Inferno flame rolls its own (Iblis-Engine 0314); a
		 * Flame Wave flame's hits (SkillHit) take the range */
		int nLo, nHi;
		if (sName == "inferno") {
			nLo = 24 * 16 / 5;
			nHi = (12 * clvl + 24) * 16 / 5;
		} else {
			nLo = (clvl + 1) * 64 * 16 / 5;
			nHi = (clvl + 10) * 64 * 16 / 5;
		}
		if (pDamage->nSize >= (int)sizeof(IblisSkillDamage) && pDamage->bRoll) {
			unsigned int nSeed = pDamage->nRollSeed;
			if (sName == "inferno") {
				int i = D1Random(nSeed, clvl);
				i += D1Random(nSeed, 2);
				nLo = nHi = (8 * i + 16 + ((8 * i + 16) >> 1)) * 16 / 5;
			} else {
				nLo = nHi = (D1Random(nSeed, 10) + clvl + 1) * 64 * 16 / 5;
			}
		}
		pDamage->nMin = nLo;
		pDamage->nMax = nHi;
		return 1;
	} else {
		return 0;   /* the row's own: the runes and the rest (docs/AUDIT.md 2.2) */
	}
	pDamage->nMin = (lo > 0 ? lo : 0) << 8;
	pDamage->nMax = (hi > lo ? hi : lo) << 8;
	/* one missile's damage, Diablo's dice from Diablo's generator (Iblis-Engine 0314) */
	if (pDamage->nSize >= (int)sizeof(IblisSkillDamage) && pDamage->bRoll) {
		/* Nova and Flash roll once a cast (AddNova, AddFlash), each spark, bolt or ball of the others its own */
		const int d = SpellRoll(sName, clvl, sl, mag, sName == "nova" || sName == "flash" ? pDamage->nCastSeed : pDamage->nRollSeed);
		if (d >= 0)
			pDamage->nMin = pDamage->nMax = d << 8;
	}
	return 1;
}

} // namespace

/* Diablo's chance to hit, for its four classes in its places (Iblis-Engine 0316 "combat.hit", the places' "hitRule";
 * owner, 2026-12-10: Diablo's combat for Diablo's classes, Diablo II's classes keep their own). Hellfire 1.01's
 * (devilution): a Diablo class's blow (PlrHitMonst) and arrow (MonsterMHit), and a monster's blow (M_TryH2HHit) and
 * arrow (PlayerMHit) on a Diablo class. Item to-hit is Diablo's percent (item_tohit_percent); armour is the
 * armorclass stat (items, and a monster's own armour); a missile's distance is the squares between the two units,
 * where Diablo counts the missile's steps. Spells are not rolled here (Diablo II's spells don't roll). */
static int DiabloClass(const char *szClass)
{
	static const char *const k[] = { "Warrior", "Rogue", "Sorcerer", "Monk" };
	for (int i = 0; i < 4; ++i)
		if (szClass && strcmp(szClass, k[i]) == 0)
			return i + 1;   /* 1 Warrior, 2 Rogue, 3 Sorcerer, 4 Monk */
	return 0;
}

/* Diablo's block (Iblis-Engine 0317, asked with bBlock): a Diablo class blocks a monster's blow or arrow only while
 * standing or attacking, holding a shield (the Monk also a staff, one one-handed weapon alone, or nothing: Hellfire's
 * CalcPlrItemVals), by Dexterity + its class's bonus (Warrior 30, Rogue 20, Sorcerer 10, Monk 25: ToBlkTbl) + 2 x
 * (its level - the monster's), 0 to 100 (M_TryH2HHit, PlayerMHit). Diablo's monsters never block a Diablo class. */
static int BlockChance(IblisHitChance *pHit)
{
	if (pHit->nAttackerType == IBLIS_UNIT_PLAYER && pHit->nDefenderType == IBLIS_UNIT_MONSTER) {
		if (!DiabloClass(pHit->szAttackerClass))
			return 0;
		pHit->nChance = 0;
		return 1;
	}
	if (pHit->nAttackerType != IBLIS_UNIT_MONSTER || pHit->nDefenderType != IBLIS_UNIT_PLAYER)
		return 0;
	const int nClass = DiabloClass(pHit->szDefenderClass);
	if (!nClass)
		return 0;
	static const int kToBlk[5] = { 0, 30, 20, 10, 25 };
	const int nMode = pHit->nDefenderMode;   /* standing (1, 5 in town) or attacking (7, 8) */
	const int bStill = nMode == 1 || nMode == 5 || nMode == 7 || nMode == 8;
	const int bFlag = (pHit->nDefenderHands & 1) || (nClass == 4 && (pHit->nDefenderHands & (2 | 4 | 8)));
	if (!bStill || !bFlag) {
		pHit->nChance = 0;
		return 1;
	}
	int blk = pHit->nDefenderDexterity + kToBlk[nClass] + 2 * (pHit->nDefenderLevel - pHit->nAttackerLevel);
	pHit->nChance = blk < 0 ? 0 : blk > 100 ? 100 : blk;
	return 1;
}

int DarkeningMonsterKind(const char *szClass);   /* darkening_native.cpp */

/* Diablo's damage for a Diablo class's melee blow on a monster (Iblis-Engine 0318, asked with bDamage), from Hellfire's
 * PlrHitMonst: Diablo II's +50 % for a blunt weapon on undead is dropped (phase 0); then (phase 1) the Warrior hits
 * twice as hard one time in a hundred for each of his levels, and a sword (or dagger) does half on undead and half again
 * on animals, a mace (or club, hammer) the other way round, the mace taking precedence when both are held; then
 * Hellfire's "of devastation", Doppelganger's, Jester's, "of peril" and "of decay". */
static int BlowDamage(IblisHitChance *pHit)
{
	const int nClass = DiabloClass(pHit->szAttackerClass);
	if (pHit->nAttackerType != IBLIS_UNIT_PLAYER || pHit->nDefenderType != IBLIS_UNIT_MONSTER || !nClass)
		return 0;
	if (pHit->nDamagePhase == 0) {
		pHit->nChance = 0;
		return 1;
	}
	if (pHit->nDamagePhase == 2) {
		/* Diablo's own base damage (CalcPlrItemVals, PlrHitMonst): his weapons' damage rolled, the items' percent on
		 * it, their flat damage, then his class's bonus from level and attributes, whole points. With no weapon, 1
		 * (to 3 with a shield; the Monk at least level / 2 to level). Diablo II's flat damage is its own min and max
		 * stats: the middle of what they add to the weapons is Diablo's one number. */
		if (pHit->nSize < (int)(offsetof(IblisHitChance, nDamagePercent) + sizeof(int)))
			return 0;
		const int nKinds = pHit->nWeaponKinds;
		int mind = pHit->nWeaponMin, maxd = pHit->nWeaponMax, flat = 0, pctWeapon = 0;
		if (mind == 0 && maxd == 0) {
			mind = maxd = 1;
			if (nKinds & 16)
				maxd = 3;
			if (nClass == 4) {
				if (mind < pHit->nAttackerLevel >> 1)
					mind = pHit->nAttackerLevel >> 1;
				if (maxd < pHit->nAttackerLevel)
					maxd = pHit->nAttackerLevel;
			}
		} else {
			/* Diablo II folds a weapon's own enhanced damage into the min and max (Iblis-Engine 0377's
			 * nWeaponPercent says how much): take it out of the flat part, so it multiplies the roll below */
			int wp = 0;
			if (pHit->nSize >= (int)(offsetof(IblisHitChance, nWeaponPercent) + sizeof(int)))
				wp = pHit->nWeaponPercent;
			const int wmin = pHit->nWeaponMin * (100 + wp) / 100, wmax = pHit->nWeaponMax * (100 + wp) / 100;
			flat = (pHit->nDamageMin - wmin + pHit->nDamageMax - wmax) / 2;
			if (flat < 0)
				flat = 0;
			pctWeapon = wp;
		}
		const int lvl = pHit->nAttackerLevel, str = pHit->nAttackerStrength, dex = pHit->nAttackerDexterity;
		int dmod;
		if (nClass == 2)   /* the Rogue */
			dmod = lvl * (str + dex) / 200;
		else if (nClass == 4)   /* the Monk: a staff or bare hands, or another weapon */
			dmod = lvl * (str + dex) / ((nKinds & 8) && !(nKinds & 4) ? 300 : 150);
		else
			dmod = lvl * str / 100;
		unsigned int nSeed = pHit->nRollSeed;
		int dam = D1Random(nSeed, maxd - mind + 1) + mind;
		/* Diablo's _pIBonusDam: every item's percent on the roll (CalcPlrItemVals tdpc, PlrHitMonst), the weapon's own
		 * included */
		dam += dam * (pHit->nDamagePercent + pctWeapon) / 100;
		dam += flat;
		/* Hellfire's "of peril" (PlrHitMonst, a melee blow): the player takes this much himself (dam2, before his
		 * class's bonus) and his damage-taken power (_pIGetHit: Diablo II's damage reduced, the other way round), down
		 * to 1 life, through Iblis-Engine 0360; the monster takes double (phase 1) */
		if (!pHit->bMissile && gpSpells->nSize >= (int)(offsetof(IblisEngine, HitAttackerLoseLife) + sizeof(void *))
		    && gpSpells->HitAttackerLoseLife && gpSpells->HitAttackerStat("item_d1peril") > 0) {
			const int dam2 = dam - gpSpells->HitAttackerStat("normal_damage_reduction");
			if (dam2 >= 0)
				gpSpells->HitAttackerLoseLife(dam2 << 8);
		}
		/* An arrow (Iblis-Engine 0324, bMissile; MonsterMHit): the Rogue's whole class bonus, the others' half */
		dam += (pHit->bMissile && nClass != 2) ? dmod / 2 : dmod;
		pHit->nPhysDamage = (dam > 0 ? dam : 0) << 8;
		pHit->nChance = 1;
		return 1;
	}
	unsigned int nSeed = pHit->nRollSeed;
	int dam = pHit->nPhysDamage;
	if (nClass == 1 && D1Random(nSeed, 100) < pHit->nAttackerLevel)
		dam *= 2;
	const int nKind = DarkeningMonsterKind(pHit->szDefenderClass);
	const int nWeapon = (pHit->nWeaponKinds & 2) ? 2 : (pHit->nWeaponKinds & 1) ? 1 : 0;   /* 1 sword, 2 mace */
	if (nKind == 0 && nWeapon == 1)
		dam -= dam >> 1;
	else if (nKind == 0 && nWeapon == 2)
		dam += dam >> 1;
	else if (nKind == 2 && nWeapon == 2)
		dam -= dam >> 1;
	else if (nKind == 2 && nWeapon == 1)
		dam += dam >> 1;
	/* Hellfire's item powers on the blow, in PlrHitMonst's order and from its draws (Iblis-Engine 0359's
	 * HitAttackerStat): "of devastation" triples it at its chance (5 %), Jester's times a roll of 0 to 200 where every
	 * point over 100 counts five times (0 to 600 %) */
	const bool bStats = gpSpells->nSize >= (int)(offsetof(IblisEngine, HitAttackerStat) + sizeof(void *)) && gpSpells->HitAttackerStat;
	const int nDevastation = bStats ? gpSpells->HitAttackerStat("item_d1devastation") : 0;
	if (nDevastation > 0 && D1Random(nSeed, 100) < nDevastation)
		dam *= 3;
	/* Doppelganger's: at its chance (10 %), a copy of a plain monster (not a unique, not Diablo) beside it, drawn only
	 * for such a monster as in Hellfire 1.01 (AddDoppelganger, Iblis-Engine 0361) */
	const bool bClone = gpSpells->nSize >= (int)(offsetof(IblisEngine, HitDefenderClone) + sizeof(void *)) && gpSpells->HitDefenderClone;
	const int nDoppelganger = bStats && bClone ? gpSpells->HitAttackerStat("item_d1doppelganger") : 0;
	if (nDoppelganger > 0 && _strnicmp(pHit->szDefenderClass, "The Dark Lord", 13) != 0 && gpSpells->HitDefenderClone(0)
	    && D1Random(nSeed, 100) < nDoppelganger)
		gpSpells->HitDefenderClone(1);
	if (bStats && gpSpells->HitAttackerStat("item_d1jesters") > 0) {
		int r = D1Random(nSeed, 201);
		if (r >= 100)
			r = 100 + (r - 100) * 5;
		dam = (int)((long long)dam * r / 100);
	}
	if (bStats && gpSpells->HitAttackerStat("item_d1peril") > 0)   /* "of peril": double to the monster */
		dam <<= 1;
	/* "of decay" (WeaponDur, after a landed blow): each weapon in hand with it loses 5 from its enhanced damage, and
	 * crumbles at -100 % (Iblis-Engine 0362, once the hit is done) */
	if (bStats && gpSpells->nSize >= (int)(offsetof(IblisEngine, HitAttackerWeaponDecay) + sizeof(void *))
	    && gpSpells->HitAttackerWeaponDecay && gpSpells->HitAttackerStat("item_d1decay") > 0)
		gpSpells->HitAttackerWeaponDecay("item_d1decay", -100);
	pHit->nPhysDamage = dam;
	return 1;
}

int DarkeningMonsterAlwaysHitBack(const char *szClass);   /* darkening_native.cpp */

/* Diablo's hit recovery (Iblis-Engine 0319, asked with bRecovery): a monster hit by a Diablo class is hit back when the
 * hit takes at least its level + 3 life, the Hidden, Stalker, Unseen and Illusion Weaver always (M_StartHit); a Diablo
 * class is hit back when a hit takes at least its level in life (StartPlrHit). Other pairs keep Diablo II's. */
static int HitRecovery(IblisHitChance *pHit)
{
	const int nLife = pHit->nPhysDamage >> 8;
	if (pHit->nDefenderType == IBLIS_UNIT_MONSTER && pHit->nAttackerType == IBLIS_UNIT_PLAYER
	    && DiabloClass(pHit->szAttackerClass)) {
		pHit->nChance = DarkeningMonsterAlwaysHitBack(pHit->szDefenderClass) || nLife >= pHit->nDefenderLevel + 3 ? 100 : 0;
		return 1;
	}
	if (pHit->nDefenderType == IBLIS_UNIT_PLAYER && DiabloClass(pHit->szDefenderClass)) {
		pHit->nChance = nLife >= pHit->nDefenderLevel ? 100 : 0;
		return 1;
	}
	return 0;
}

/* the least chance a missile on a player has in level nLevelId: 10, raised to 20, 25 and 30 in Hell's last three levels
 * (PlayerMHit's currlevel 14 to 16) */
static int MissileFloor(int nLevelId)
{
	static int anHell[3] = { -2, -2, -2 };
	if (anHell[0] == -2 && gpSpells) {
		anHell[0] = gpSpells->LevelIdByName("Darkening - Hell 2");
		anHell[1] = gpSpells->LevelIdByName("Darkening - Hell 3");
		anHell[2] = gpSpells->LevelIdByName("Darkening - Hell 4");
	}
	int nFloor = 10;
	for (int i = 0; i < 3; ++i)
		if (nLevelId == anHell[i] && nFloor < 20 + 5 * i)
			nFloor = 20 + 5 * i;
	return nFloor;
}

/* A monster's spell or a trap's shot, which Diablo II doesn't roll (Iblis-Engine 0378): Diablo's PlayerMHit on a player
 * (a magic missile 40 + 2 (monster level - player level) - 2 distance, a trap's magic missile 40, a trap's arrow
 * 100 - armour / 2 - 2 distance, the armour with a fifth of his Dexterity), and MonsterTrapHit on a monster a trap's
 * missile meets (90 - its armour - distance, 5 to 95). Diablo II's classes keep Diablo II's (always hit). */
static int SpellMissileChance(IblisHitChance *pHit)
{
	if (pHit->nDefenderType == IBLIS_UNIT_MONSTER) {
		if (!pHit->bTrap)
			return 0;
		int hper = 90 - pHit->nDefenderArmorClass - pHit->nDistance;
		pHit->nChance = hper < 5 ? 5 : hper > 95 ? 95 : hper;
		return 1;
	}
	if (pHit->nDefenderType != IBLIS_UNIT_PLAYER || !DiabloClass(pHit->szDefenderClass))
		return 0;
	const int tac = pHit->nDefenderArmorClass + pHit->nDefenderDexterity / 5;
	int hper;
	if (pHit->bTrap)
		hper = pHit->bMagic ? 40 : 100 - (tac >> 1) - (pHit->nDistance << 1);
	else
		hper = 40 - (pHit->nDefenderLevel << 1) - (pHit->nDistance << 1) + (pHit->nAttackerLevel << 1);
	const int nFloor = MissileFloor(pHit->nLevelId);
	pHit->nChance = hper < nFloor ? nFloor : hper > 100 ? 100 : hper;
	return 1;
}

/* A monster's melee blow on a Diablo class with Reflect's charges (Iblis-Engine 0379, nDamagePhase 3; Hellfire's
 * MonsterAttackPlayer): one spent, 20 to 29 percent of the blow sent back to the monster (which can kill it) and taken
 * off what he takes */
static int ReflectBlow(IblisHitChance *pHit)
{
	if (!DiabloClass(pHit->szDefenderClass) || gpSpells->nSize < (int)(offsetof(IblisEngine, HitReflect) + sizeof(void *))
	    || !gpSpells->HitReflect || gpSpells->HitDefenderStat("item_d1reflect") <= 0)
		return 0;
	gpSpells->HitDefenderAddStat("item_d1reflect", -1);
	unsigned int nSeed = pHit->nRollSeed;
	const int mdam = (int)((long long)pHit->nPhysDamage * (D1Random(nSeed, 10) + 20) / 100);
	gpSpells->HitReflect(mdam);
	pHit->nPhysDamage -= mdam;
	return 1;
}

static int HitChance(IblisHitChance *pHit)
{
	if (pHit->nSize >= (int)(offsetof(IblisHitChance, nRollSeed) + sizeof(unsigned int)) && pHit->bDamage && pHit->nDamagePhase == 3)
		return ReflectBlow(pHit);
	if (pHit->nSize >= (int)(offsetof(IblisHitChance, bMagic) + sizeof(int)) && pHit->bSpell)
		return SpellMissileChance(pHit);
	if (pHit->nSize >= (int)sizeof(IblisHitChance) && pHit->bRecovery)
		return HitRecovery(pHit);
	if (pHit->nSize >= (int)(offsetof(IblisHitChance, nRollSeed) + sizeof(unsigned int)) && pHit->bDamage)
		return BlowDamage(pHit);
	if (pHit->nSize >= (int)(offsetof(IblisHitChance, nDefenderHands) + sizeof(int)) && pHit->bBlock)
		return BlockChance(pHit);
	if (pHit->nAttackerType == IBLIS_UNIT_PLAYER && pHit->nDefenderType == IBLIS_UNIT_MONSTER) {
		const int nClass = DiabloClass(pHit->szAttackerClass);
		if (!nClass)
			return 0;   /* Diablo II's classes keep Diablo II's combat */
		int hper;
		if (!pHit->bMissile) {   /* PlrHitMonst */
			hper = (pHit->nAttackerDexterity >> 1) + pHit->nAttackerLevel + 50 - pHit->nDefenderArmorClass;
			if (nClass == 1)
				hper += 20;
		} else {   /* MonsterMHit, an arrow (Hellfire: the Warrior's +10) */
			hper = pHit->nAttackerDexterity + pHit->nAttackerLevel - pHit->nDefenderArmorClass
			    - ((pHit->nDistance * pHit->nDistance) >> 1) + 50;
			if (nClass == 2)
				hper += 20;
			if (nClass == 1)
				hper += 10;
		}
		hper += pHit->nAttackerToHitPercent;
		pHit->nChance = hper < 5 ? 5 : hper > 95 ? 95 : hper;
		return 1;
	}
	if (pHit->nAttackerType == IBLIS_UNIT_MONSTER && pHit->nDefenderType == IBLIS_UNIT_PLAYER) {
		if (!DiabloClass(pHit->szDefenderClass))
			return 0;
		int nAc = pHit->nDefenderArmorClass;
		/* Hellfire's armour against demons and undead (MonsterAttackPlayer, a melee blow only: 40 and 20 more, whatever
		 * the item's number), read from his items while the chance is asked (Iblis-Engine 0384) */
		if (!pHit->bMissile && gpSpells->nSize >= (int)(offsetof(IblisEngine, HitDefenderStat) + sizeof(void *))
		    && gpSpells->HitDefenderStat) {
			const int nKind = DarkeningMonsterKind(pHit->szAttackerClass);
			if (nKind == 1 && gpSpells->HitDefenderStat("item_d1acdemon") > 0)
				nAc += 40;
			if (nKind == 0 && gpSpells->HitDefenderStat("item_d1acundead") > 0)
				nAc += 20;
		}
		int hper, nFloor;
		if (!pHit->bMissile) {   /* M_TryH2HHit */
			hper = pHit->nAttackerAttackRating + 2 * (pHit->nAttackerLevel - pHit->nDefenderLevel) + 30 - nAc
			    - pHit->nDefenderDexterity / 5;
			nFloor = 15;
		} else {   /* PlayerMHit, an arrow */
			hper = pHit->nAttackerAttackRating + ((pHit->nAttackerLevel - pHit->nDefenderLevel) << 1) + 30
			    - (pHit->nDistance << 1) - (nAc + pHit->nDefenderDexterity / 5);
			nFloor = 10;
		}
		/* Hell's last three levels (14 to 16) raise the floor */
		if (pHit->bMissile && nFloor < MissileFloor(pHit->nLevelId))
			nFloor = MissileFloor(pHit->nLevelId);
		else if (!pHit->bMissile) {
			const int nHell = MissileFloor(pHit->nLevelId);
			if (nHell > 10 && nFloor < nHell)
				nFloor = nHell;
		}
		pHit->nChance = hper < nFloor ? nFloor : hper > 100 ? 100 : hper;
		return 1;
	}
	return 0;
}

/* the spells whose hits take Diablo's damage from the caster (SpellDamage), under their names and their scrolls' */
static const char *const kDamageSpells[] = { "Firebolt", "Fireball", "Elemental", "Immolation", "Holy Bolt", "Charged Bolt",
	"Lightning", "Chain Lightning", "Nova", "Flash", "Blood Star", "Fire Wall", "Ring of Fire", "Lightning Wall", "Inferno",
	"Flame Wave", "Guardian" };

/* a spell's skill.cast behaviour, under its name and its scroll's ("darkening:Scroll of <spell>", tools/engine_pack.py) */
static void RegisterSpell(const IblisEngine *pEngine, const char *szName, void *pfnBehaviour)
{
	pEngine->Register("skill.cast", szName, pfnBehaviour);   /* the engine keeps its own copy of each name */
	const std::string sScroll = std::string("darkening:Scroll of ") + (szName + 10);
	pEngine->Register("skill.cast", sScroll.c_str(), pfnBehaviour);
}

/* called from IblisModInit */
void RegisterSpells(const IblisEngine *pEngine)
{
	gpSpells = pEngine;
	pEngine->Register("combat.hit", "darkening.hit", (void *)&HitChance);
	for (const char *szSpell : kDamageSpells) {
		pEngine->Register("skill.damage", (std::string("damage:darkening:") + szSpell).c_str(), (void *)&SpellDamage);
		pEngine->Register("skill.damage", (std::string("damage:darkening:Scroll of ") + szSpell).c_str(), (void *)&SpellDamage);
	}
	RegisterSpell(pEngine, "darkening:Healing", (void *)&Healing);
	RegisterSpell(pEngine, "darkening:Berserk", (void *)&Berserk);
	RegisterSpell(pEngine, "darkening:Reflect", (void *)&Reflect);
	RegisterSpell(pEngine, "darkening:Infravision", (void *)&Infravision);
	pEngine->Register("skill.summon", "summon:darkening:Golem", (void *)&GolemStats);
	RegisterSpell(pEngine, "darkening:Mana", (void *)&ManaSpell);
	RegisterSpell(pEngine, "darkening:the Magi", (void *)&Magi);
	RegisterSpell(pEngine, "darkening:Town Portal", (void *)&TownPortal);
	RegisterSpell(pEngine, "darkening:Warp", (void *)&Warp);
	RegisterSpell(pEngine, "darkening:Item Repair", (void *)&ItemRepair);
	RegisterSpell(pEngine, "darkening:Staff Recharge", (void *)&StaffRecharge);
	RegisterSpell(pEngine, "darkening:Trap Disarm", (void *)&TrapDisarm);
	RegisterSpell(pEngine, "darkening:Search", (void *)&Search);
	RegisterSpell(pEngine, "darkening:Search Spell", (void *)&Search);   /* the book's (Hellfire's), costing mana */
	static const char *const kBooks[] = { "d72", "d73", "d74", "d75" };   /* the spellbooks' misc codes */
	for (const char *szBook : kBooks) {
		pEngine->Register("item.use", szBook, (void *)&ReadBook);
		pEngine->Register("item.requirement", (std::string("requirement:") + szBook).c_str(), (void *)&BookRequirement);
	}
	for (const auto &t : kPotions)
		pEngine->Register("item.use", t.szCode, (void *)&DrinkPotion);
	/* the staves (weapons.txt type staf: Short Staff of Mana, the two Short Staves, Long, Composite, Quarter and War, in
	 * their three tiers) */
	static const char *const kStaves[] = { "05", "24", "97", "98", "99", "9a", "9b" };
	for (const char *szStaff : kStaves)
		for (const char cTier : { 'd', 'e', 'f' })
			pEngine->Register("item.requirement", (std::string("requirement:") + cTier + szStaff).c_str(), (void *)&StaffRequirement);
	static const char *const kRuneCodes[] = { "da1", "da2", "da3", "da4", "da5" };
	for (const char *szRune : kRuneCodes)
		pEngine->Register("item.requirement", (std::string("requirement:") + szRune).c_str(), (void *)&RuneRequirement);
	RegisterSpell(pEngine, "darkening:Heal Other", (void *)&HealOther);
	RegisterSpell(pEngine, "darkening:Teleport", (void *)&Teleport);
	RegisterSpell(pEngine, "darkening:Phasing", (void *)&Phasing);
	RegisterSpell(pEngine, "darkening:Stone Curse", (void *)&StoneCurse);
	RegisterSpell(pEngine, "darkening:Blood Boil", (void *)&BloodBoil);
	RegisterSpell(pEngine, "darkening:Rage", (void *)&BloodBoil);
	pEngine->Register("missile.move", "d1s_chargedbolt_chargedbolt", (void *)&ChargedBoltSpark);
	pEngine->Register("missile.move", "d1s_lightning_lightningbolt", (void *)&LightningBolt);
	RegisterSpell(pEngine, "darkening:Flame Wave", (void *)&FlameWaveCast);
	pEngine->Register("missile.move", "d1s_flamewave_flame", (void *)&FlameWaveFlame);
	RegisterSpell(pEngine, "darkening:Inferno", (void *)&InfernoCast);
	pEngine->Register("missile.hit", "d1s_pin_multipleshotarrow", (void *)&PinningShotHit);
	pEngine->Register("missile.hit", "d1s_pin_multipleshotbolt", (void *)&PinningShotHit);
	pEngine->Register("missile.move", "d1s_trip_multipleshotarrow", (void *)&TripwireArrow);
	pEngine->Register("missile.move", "d1s_trip_multipleshotbolt", (void *)&TripwireArrow);
	pEngine->Register("missile.stop", "d1s_trip_multipleshotarrow", (void *)&TripwireStop);
	pEngine->Register("missile.stop", "d1s_trip_multipleshotbolt", (void *)&TripwireStop);
	pEngine->Register("missile.hit", "d1s_trip_multipleshotarrow", (void *)&TripwireHit);
	pEngine->Register("missile.hit", "d1s_trip_multipleshotbolt", (void *)&TripwireHit);
	for (const char *szRow : { "d1s_bone_multipleshotarrow", "d1s_bone_multipleshotbolt" })
		pEngine->Register("missile.hit", szRow, (void *)&BoneArrowHit);
	for (const char *szRow : { "d1s_dead_multipleshotarrow", "d1s_dead_multipleshotbolt" }) {
		pEngine->Register("missile.move", szRow, (void *)&DeadeyeArrow);
		pEngine->Register("missile.stop", szRow, (void *)&DeadeyeStop);
		pEngine->Register("missile.hit", szRow, (void *)&DeadeyeHit);
	}
	RegisterSpell(pEngine, "darkening:Oil Coating", (void *)&BurningOilCast);
	pEngine->Register("arrow.land", "darkening_burningoil", (void *)&BurningOilLand);
	pEngine->Register("missile.move", "d1s_oil_burst", (void *)&BurningOilBurst);
	RegisterSpell(pEngine, "darkening:Unseen", (void *)&InvisibilityCast);
	RegisterSpell(pEngine, "darkening:Blood Ritual", (void *)&BloodRitualCast);
	RegisterSpell(pEngine, "darkening:Shield Glare", (void *)&ShieldGlareCast);
	RegisterSpell(pEngine, "darkening:Stone Skin", (void *)&StoneSkinCast);
	RegisterSpell(pEngine, "darkening:Etherealize", (void *)&EtherealizeCast);
	RegisterSpell(pEngine, "darkening:Challenge", (void *)&ChallengeCast);
	RegisterSpell(pEngine, "darkening:Ricochet Shield", (void *)&RicochetCast);
	RegisterSpell(pEngine, "darkening:Identify", (void *)&IdentifyCast);
	RegisterSpell(pEngine, "darkening:Magma Spit", (void *)&MagmaCast);
	pEngine->Register("missile.move", "d1s_magma_ball", (void *)&MagmaFly);
	RegisterSpell(pEngine, "darkening:Void Rift", (void *)&VoidCast);
	pEngine->Register("missile.move", "d1s_void_rift", (void *)&VoidRift);
	RegisterSpell(pEngine, "darkening:Arrow Trap", (void *)&ArrowTrapCast);
	pEngine->Register("missile.move", "d1s_atrap_seed", (void *)&ArrowTrapFly);
	pEngine->Register("missile.stop", "d1s_atrap_seed", (void *)&ArrowTrapLay);   /* at a wall */
	pEngine->Register("missile.move", "d1s_atrap_plate", (void *)&ArrowTrapPlate);
	pEngine->Register("missile.move", "d1s_atrap_arrow", (void *)&ArrowTrapArrow);
	pEngine->Register("missile.hit", "d1s_atrap_arrow", (void *)&ArrowTrapHit);
	pEngine->Register("missile.move", "d1s_void_seed", (void *)&VoidFly);
	RegisterSpell(pEngine, "darkening:Doom Serpents", (void *)&SerpentsCast);
	pEngine->Register("missile.move", "d1s_serpent_hunt", (void *)&SerpentHunt);
	pEngine->Register("missile.stop", "d1s_void_seed", (void *)&VoidOpen);   /* at a wall */
	pEngine->Register("missile.stop", "d1s_magma_ball", (void *)&MagmaLand);   /* at a wall */
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, WornItemType) + sizeof(void *)))
		pEngine->Register("worn.effect", "worn:darkening_stafflore", (void *)&StaffLore);
	if (pEngine->nSize >= (int)(offsetof(IblisEngine, CastAs) + sizeof(void *))) {
		pEngine->Register("worn.effect", "worn:darkening_enchantment", (void *)&Enchantment);
		RegisterSpell(pEngine, "darkening:Jester's Gambit", (void *)&JesterCast);
		RegisterSpell(pEngine, "darkening:Arcane Form", (void *)&ArcaneFormCast);
		pEngine->Register("skill.cast", "darkening:Arcane Bolts", (void *)&ArcaneBoltsCast);
		pEngine->Register("missile.move", "d1s_arcane_seek", (void *)&ArcaneSeek);
		pEngine->Register("worn.effect", "worn:darkening_arcane", (void *)&ArcaneForm);
	}
	pEngine->Register("missile.move", "d1s_ricochet_out", (void *)&RicochetFly);
	pEngine->Register("missile.hit", "d1s_ricochet_out", (void *)&RicochetHit);
	pEngine->Register("missile.stop", "d1s_ricochet_out", (void *)&RicochetStop);
	pEngine->Register("missile.move", "d1s_ricochet_hop", (void *)&RicochetHop);
	pEngine->Register("missile.move", "d1s_ricochet_back", (void *)&RicochetBack);
	pEngine->Register("missile.move", "d1s_trip_snare", (void *)&TripwireSnare);
	RegisterSpell(pEngine, "darkening:Rune of Fire", (void *)&RuneOfFireCast);
	RegisterSpell(pEngine, "darkening:Rune of Light", (void *)&RuneOfLightCast);
	RegisterSpell(pEngine, "darkening:Rune of Nova", (void *)&RuneOfNovaCast);
	RegisterSpell(pEngine, "darkening:Rune of Immolation", (void *)&RuneOfImmolationCast);
	pEngine->Register("missile.move", "d1s_runeoffire_rune", (void *)&RuneOfFire);
	pEngine->Register("missile.move", "d1s_runeoflight_rune", (void *)&RuneOfLight);
	pEngine->Register("missile.move", "d1s_runeofnova_rune", (void *)&RuneOfNova);
	pEngine->Register("missile.move", "d1s_runeofimmolation_rune", (void *)&RuneOfImmolation);
	RegisterSpell(pEngine, "darkening:Rune of Stone", (void *)&RuneOfStoneCast);
	pEngine->Register("missile.move", "d1s_runeofstone_rune", (void *)&RuneOfStone);
	RegisterSpell(pEngine, "darkening:Guardian", (void *)&GuardianCast);
	RegisterSpell(pEngine, "darkening:Apocalypse", (void *)&ApocalypseCast);
	pEngine->Register("missile.move", "d1s_apocalypse_rune", (void *)&Apocalypse);
	pEngine->Register("missile.move", "d1s_guardian_rune", (void *)&Guardian);
	pEngine->Register("missile.move", "d1s_bonespirit_bonespirit", (void *)&BoneSpirit);
	pEngine->Register("missile.move", "d1s_bloodstar_bonespear", (void *)&BloodStar);
}
