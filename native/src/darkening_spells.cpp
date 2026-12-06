/* The Darkening's spells that run as native skill.cast behaviours (Iblis-Engine docs/MODDING.md, "Skills in native
 * code"; framework step D7). Each is registered under its skills.txt row's name and runs on the server when the cast
 * lands, as Diablo's own Add... function does it (Devilution's missiles.cpp: AddHeal, AddHealOther, AddTeleport,
 * AddRndTeleport, Hellfire's versions), through the engine's Skill commands.
 *
 * Diablo's squares are 2x2 of Diablo II's sub-tiles; its random draws become draws from the caster's seed.
 */
#include "IblisModApi.h"
#include <cstdio>

namespace {

const IblisEngine *gpSpells;

/* the first casts of a game in ModLog.txt (-modlog), to see each spell run */
void Note(const IblisSkillCast *pCast, const char *szWhat, int nValue, int nDone)
{
	static int nNotes;
	if (nNotes++ >= 40)
		return;
	char szLine[200];
	snprintf(szLine, sizeof(szLine), "%s (level %d, by %s at %d,%d): %s %d%s", pCast->szSkill, pCast->nSkillLevel,
	    pCast->szCasterClass, pCast->nX, pCast->nY, szWhat, nValue, nDone ? "" : " (not done)");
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

} // namespace

/* called from IblisModInit */
void RegisterSpells(const IblisEngine *pEngine)
{
	gpSpells = pEngine;
	pEngine->Register("skill.cast", "darkening:Healing", (void *)&Healing);
	pEngine->Register("skill.cast", "darkening:Heal Other", (void *)&HealOther);
	pEngine->Register("skill.cast", "darkening:Teleport", (void *)&Teleport);
	pEngine->Register("skill.cast", "darkening:Phasing", (void *)&Phasing);
	pEngine->Register("skill.cast", "darkening:Stone Curse", (void *)&StoneCurse);
}
