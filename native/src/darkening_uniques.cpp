/* The uniques' own effects in the build of the classes as Diablo II classes (docs/CLASS_TREES.md, "The uniques"; Iblis-Engine
 * 0292's worn.item): the thirteen uniques of Diablo's unused pictures and Hellfire's 25 cut ones. The stat item_d1effect holds which
 * effect a unique has, a number below; its text is "DarkeningEffect<n>Text" (tools/engine_pack.py, mod/excel/uniques.d2.txt).
 *
 * And Hellfire's item powers that 1.0 has in Diablo's own blow (darkening_spells.cpp BlowDamage), which this build's Diablo II blow
 * never asked: "of devastation", Jester's, "of peril" and "of decay".
 *
 * Part of the Darkening's native code: Sustainable Use License (native/LICENSE.md). */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "IblisModApi.h"
#include "strength.h"

static const IblisEngine *gpEngine;

/* mod/excel/uniques.d2.txt's "effect" names these numbers: a new one goes at the end, as saved items hold them */
enum {
	FX_STORMWALL = 1, FX_TWIN_SUNS, FX_MOONSINEW, FX_NIGHTS_ARC, FX_BLOODMAIL, FX_LONG_BONE, FX_GRAVEDIGGER, FX_PENANCE, FX_WHISPERING_SKULL,
	FX_BEASTS_PAW, FX_WELLSPRING, FX_HEARTSBLOOD, FX_PENTACLE, FX_TRUTH, FX_PURITY, FX_GLIMMERING, FX_JESTER, FX_ANCIENT, FX_CARNAGE,
	FX_GRAVE_CUDGEL, FX_BONEROT, FX_SPINECUTTER, FX_MARROWMAUL, FX_WITHERED, FX_OUCH, FX_CUTPURSE, FX_CHARGER
};
static const char *const kEffect = "item_d1effect";

static bool Chance(int nPercent)
{
	return gpEngine->WornRandom(100) < nPercent;
}

/* a share of the player's most life and mana back, in percent */
static void Restore(const IblisWornEffect *p, int nLife, int nMana)
{
	gpEngine->WornHeal((int)((long long)p->nMaxLife * nLife / 100), (int)((long long)p->nMaxMana * nMana / 100));
}

/* an arrow, not a spell: the skill in use is a weapon's */
static bool Arrow(const IblisWornEffect *p)
{
	return p->bMissile && (gpEngine->WornWeapon() & 2);
}

/* the enhanced damage a decaying unique is made with (uniques.d2.txt), which its kills bring it back to */
static int DecayMost(int nEffect)
{
	switch (nEffect) {
	case FX_GRAVE_CUDGEL: return 160;
	case FX_BONEROT: return 220;
	case FX_SPINECUTTER: return 220;
	case FX_MARROWMAUL: return 200;
	case FX_WITHERED: return 180;
	}
	return 0;
}

static void Effect(IblisWornEffect *p)
{
	const int nEvent = p->nEvent;
	int *const m = p->pMemory;
	const int nNow = (int)p->nFrame;   /* 25 a second */
	const bool bMonster = p->nTargetType == IBLIS_UNIT_MONSTER;
	switch (p->nEffect) {
	case FX_STORMWALL:   /* a block may let go Diablo's Nova, a ring of lightning */
		if (nEvent == IBLIS_WORN_BLOCK && Chance(25))
			gpEngine->WornCast("darkening:Nova", 12, 0);
		break;
	case FX_TWIN_SUNS:   /* a block, at most one a second: a ring of fire, then Flash, by turns */
		if (nEvent == IBLIS_WORN_BLOCK && (m[0] == 0 || nNow - m[0] >= 25)) {
			m[0] = nNow;
			gpEngine->WornCast(m[1] ? "darkening:Flash" : "darkening:Ring of Fire", 6, 0);
			m[1] = !m[1];
		}
		break;
	case FX_MOONSINEW:   /* each arrow that lands takes 4 mana and hits 1 % harder for every 2 of the most mana; without it, feebly */
		if (nEvent == IBLIS_WORN_HIT && Arrow(p)) {
			const int nBonus = (p->nMaxMana >> 8) / 2;
			p->nPercent = gpEngine->WornSpendMana(4 << 8) ? 100 + (nBonus > 200 ? 200 : nBonus) : 25;
		}
		break;
	case FX_NIGHTS_ARC: {   /* 12 % harder for each point of light radius lost */
		const int nLight = gpEngine->WornStat("item_lightradius", 0);
		if (nEvent == IBLIS_WORN_HIT && Arrow(p) && nLight < 0)
			p->nPercent = 100 + 12 * (nLight < -12 ? 12 : -nLight);
		break;
	}
	case FX_LONG_BONE:
		if (nEvent == IBLIS_WORN_KILL && p->bTargetUndead && Chance(20))
			gpEngine->WornRaise();
		break;
	case FX_GRAVEDIGGER:
		if (nEvent == IBLIS_WORN_KILL && p->bTargetUndead && Chance(30))
			gpEngine->WornDropAgain();
		break;
	case FX_WHISPERING_SKULL:
		if (nEvent == IBLIS_WORN_KILL)
			gpEngine->WornRecharge(1);
		break;
	case FX_BEASTS_PAW:   /* bare hands only */
		if (nEvent == IBLIS_WORN_HIT && !p->bMissile && gpEngine->WornWeapon() == 2)
			p->nPercent = 200;
		break;
	case FX_WELLSPRING:
		if (nEvent == IBLIS_WORN_KILL)
			Restore(p, 0, 3);
		break;
	case FX_PENTACLE:   /* every ten seconds its ward takes one blow whole */
		if (nEvent == IBLIS_WORN_STRUCK && p->nDamage > 0 && (m[0] == 0 || nNow - m[0] >= 250)) {
			m[0] = nNow;
			p->nPercent = 0;
		}
		break;
	case FX_TRUTH:
		if (nEvent == IBLIS_WORN_HIT && p->bTargetGreat)
			p->nPercent = 125;
		break;
	case FX_PURITY:
		if (nEvent == IBLIS_WORN_KILL && (p->bTargetUndead || p->bTargetDemon))
			Restore(p, 3, 0);
		break;
	case FX_GLIMMERING:   /* it parries by itself */
		if (nEvent == IBLIS_WORN_STRUCK && !p->bMissile && Chance(15))
			p->nPercent = 0;
		break;
	case FX_JESTER:   /* a kill may set off any of six spells */
		if (nEvent == IBLIS_WORN_KILL && Chance(20)) {
			static const struct { const char *szSkill; int bAim; } kSpells[] = {
				{ "darkening:Nova", 0 }, { "darkening:Flash", 0 }, { "darkening:Ring of Fire", 0 },
				{ "darkening:Charged Bolt", 1 }, { "darkening:Fireball", 1 }, { "darkening:Chain Lightning", 1 } };
			const auto &t = kSpells[gpEngine->WornRandom(6)];
			gpEngine->WornCast(t.szSkill, 8, t.bAim);
		}
		break;
	case FX_ANCIENT:   /* double damage to one not hurt yet */
		if (nEvent == IBLIS_WORN_HIT && bMonster && p->nTargetLife >= p->nTargetMaxLife)
			p->nPercent = 200;
		break;
	case FX_CARNAGE:   /* each kill within six seconds of the last: 10 % more, to 50 % */
		if (m[0] && nNow - m[1] > 150)
			m[0] = 0;
		if (nEvent == IBLIS_WORN_KILL) {
			m[0] = m[0] < 5 ? m[0] + 1 : 5;
			m[1] = nNow;
		} else if (nEvent == IBLIS_WORN_HIT)
			p->nPercent = 100 + 10 * m[0];
		break;
	case FX_GRAVE_CUDGEL: case FX_BONEROT: case FX_SPINECUTTER: case FX_MARROWMAUL: case FX_WITHERED:   /* what each kill feeds */
		if (nEvent == IBLIS_WORN_KILL)
			gpEngine->WornEnhance(30, DecayMost(p->nEffect), -1000);
		break;
	case FX_CHARGER:   /* his charge runs on through all of them (item_d1chargethrough); a quarter more damage for three seconds after its last blow */
		if (nEvent == IBLIS_WORN_HIT && gpEngine->nSize >= (int)(offsetof(IblisEngine, WornSkill) + sizeof(void *))
		    && gpEngine->WornSkill("darkening:Horned Charge"))
			m[0] = nNow;
		else if (nEvent == IBLIS_WORN_STRUCK && m[0] && nNow - m[0] < 75)
			p->nPercent = 125;
		break;
	case FX_OUCH:
		if (nEvent == IBLIS_WORN_STRUCK && !p->bMissile && Chance(25))
			gpEngine->WornStun(25);
		break;
	}
}

/* Hellfire's powers on a blow (PlrHitMonst), each by its own stat */
static void Devastation(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_HIT && (gpEngine->WornWeapon() & 2) && Chance(p->nEffect))
		p->nPercent = 300;
}

/* a roll of 0 to 200 where every point over 100 counts five times */
static void Jesters(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_HIT || !(gpEngine->WornWeapon() & 2))
		return;
	const int r = gpEngine->WornRandom(201);
	p->nPercent = r < 100 ? r : 100 + (r - 100) * 5;
}

/* twice the damage to the monster, once to him who strikes; a melee blow's */
static void Peril(IblisWornEffect *p)
{
	if (p->nEvent != IBLIS_WORN_HIT || p->bMissile || !(gpEngine->WornWeapon() & 2))
		return;
	gpEngine->WornLoseLife(p->nDamage);
	p->nPercent = 200;
}

/* each blow takes its number from the weapon's enhanced damage, and at -100 % it crumbles (WeaponDur) */
static void Decay(IblisWornEffect *p)
{
	if (p->nEvent == IBLIS_WORN_HIT && (gpEngine->WornWeapon() & 2))
		gpEngine->WornEnhance(-p->nEffect, 0, -100);
}

/* whether the user of an item.use behaviour wears a unique (by its uniqueitems.txt index): the potions' two effects, as Diablo's
 * potions are drunk by the Darkening's own code (darkening_spells.cpp DrinkPotion), which worn.item is never asked about */
bool DarkeningWearsUnique(const char *szIndex)
{
	if (!gpEngine || !Strength().bOn || !gpEngine->UserItems || !gpEngine->UserItemInfo)
		return false;
	static IblisUserItem aItems[256];
	const int n = gpEngine->UserItems(aItems, 256);
	for (int i = 0; i < n && i < 256; i++) {
		IblisUserItemInfo tInfo = {};
		tInfo.nSize = sizeof(tInfo);
		if (aItems[i].nPlace == 0 && aItems[i].nQuality == IBLIS_QUALITY_UNIQUE && gpEngine->UserItemInfo(aItems[i].nItemId, &tInfo)
		    && strcmp(tInfo.szUnique, szIndex) == 0)
			return true;
	}
	return false;
}

/* a unique's effect as the caster of a skill or the owner of a missile wears it */
bool DarkeningCasterHasPenance()
{
	return Strength().bOn && gpEngine->SkillWears(kEffect, FX_PENANCE) != 0;
}
bool DarkeningCasterHasMantle()
{
	return Strength().bOn && gpEngine->SkillWears(kEffect, FX_CUTPURSE) != 0;
}
bool DarkeningStarIsBloodmail()
{
	return Strength().bOn && gpEngine->MissileOwnerWears(kEffect, FX_BLOODMAIL) != 0;
}

/* called from IblisModInit */
void RegisterUniques(const IblisEngine *pEngine)
{
	gpEngine = pEngine;
	if (!Strength().bOn || pEngine->nSize < (int)(offsetof(IblisEngine, MissileOwnerWears) + sizeof(void *)))
		return;
	pEngine->Register("worn.item", "worn:item_d1effect", (void *)&Effect);
	pEngine->Register("worn.effect", "worn:item_d1devastation", (void *)&Devastation);
	pEngine->Register("worn.effect", "worn:item_d1jesters", (void *)&Jesters);
	pEngine->Register("worn.effect", "worn:item_d1peril", (void *)&Peril);
	pEngine->Register("worn.item", "worn:item_d1decay", (void *)&Decay);
}
