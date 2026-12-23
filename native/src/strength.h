/* Diablo II's strength for the drops (owner, 2026-12-22; docs/CLASS_TREES.md): the pack of the classes as Diablo II classes
 * (tools/engine_pack.py --classes diablo2) has data/darkening/strength.txt, and with it Diablo's drops keep Diablo's rolls of
 * whether and what kind of thing drops, but go by Diablo II's levels: a base in the three tiers its item level reaches, affixes
 * and uniques by their levels there, and rares. Without the file (1.0) nothing here is used.
 *
 *   base    d1Index  tier  code  level     (tier 0 normal, 1 exceptional, 2 elite; Diablo's item index as Hellfire counts it)
 *   prefix  key      level rare            (as magicprefix's; suffix the same)
 *   unique  name     level code
 *   own     name     level code  base    (a unique Diablo's list hasn't: Diablo's index of its base, or its class type)
 *   class   type     tier  code  level kind   (a class's own item, which Diablo has no index for; the kind of thing it is:
 *                                          gloves, armour, weapon or staff)
 *   area    dungeon level  normal  nightmare  hell
 *
 * Part of the Darkening's native code: Sustainable Use License (native/LICENSE.md). */
#ifndef DARKENING_STRENGTH_H
#define DARKENING_STRENGTH_H
#include <map>
#include <string>
#include <vector>

struct StrengthTier {
	std::string sCode;
	int nLevel;
};
struct StrengthAffix {
	int nLevel;
	bool bRare;
};
struct StrengthTables {
	bool bOn = false;
	std::map<int, StrengthTier> aBase[3];
	std::map<std::string, StrengthAffix> aAffix[2];   // 0 suffixes, 1 prefixes
	std::map<std::string, StrengthTier> aUnique;
	std::map<std::string, std::vector<std::string> > aOwn;        // by base index or class type: names in aUnique
	std::map<int, std::vector<int> > aArea;
	std::map<std::string, std::map<int, StrengthTier> > aClass;   // by type, then tier
	std::map<std::string, std::string> aClassKind;                // by type
};
const StrengthTables &Strength();   // darkening_native.cpp

/* the area level of a dungeon level (1 to 24) */
inline int StrengthArea(int nDlvl, int nDifficulty)
{
	const auto it = Strength().aArea.find(nDlvl);
	const int d = nDifficulty < 0 ? 0 : nDifficulty > 2 ? 2 : nDifficulty;
	return it == Strength().aArea.end() ? 1 : it->second[d];
}
#endif
