/* Diablo's stores (Devilution stores.cpp), on Iblis-Engine's store box (0154, its lists 0180) and its QuestGiveItem
 * (0181; the item whole since 0187): what each townsperson has for sale is made by Devilution's own items.cpp (SpawnSmith ... SpawnPremium, from
 * SetupTownStores each time the player comes into town), kept per player, shown as stores.cpp shows it, and bought as
 * stores.cpp sells it (the gold taken, the item put in his inventory). So far Griswold's basic and premium items and
 * Adria's items; the rest of the stores follow (docs/HANDOFF.md, "Townsfolk").
 *
 * Differences from Diablo: the player's strength, magic and dexterity that make an item red are his base ones (Diablo's
 * count his items); whether the item fits his inventory is known when it is put there, so "no room" shows after "Yes"
 * rather than before the question; the item goes where Diablo II puts a bought item, not where StoreAutoPlace would. A
 * magic item is the Darkening's affix rows with the numbers Diablo drew for it, each scaled from Diablo's range to the
 * row's; where Diablo draws two numbers for one power (TOHIT_DAMP's to-hit beside its damage), the row's to-hit follows
 * the damage's draw. */
#include "all.h"
#include "IblisModApi.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>

extern const IblisEngine *gpEngine;
extern "C" const char *DarkeningItemCode(int nIndex);   // darkening_native.cpp: Diablo's item index as the base's code
extern "C" const char *DarkeningAffixKey(int bPrefix, int nIndex);   // darkening_native.cpp: Diablo's affix as its row's key
extern "C" const char *DarkeningAffixByName(int bPrefix, const char *szKey);   // darkening_native.cpp: NULL when no row

namespace {

/* stores.cpp's menus as the store box's: Diablo's talk_id for the lists the Darkening shows */
enum { MENU_SBUY = 300, MENU_CONFIRM, MENU_NOMONEY, MENU_NOROOM };

struct PlayerStores {
	unsigned int nPlayerId;
	bool bMade;
	ItemStruct aSmith[SMITH_ITEMS];
	ItemStruct aPremium[SMITH_PREMIUM_ITEMS];
	int nNumPremium, nPremiumLevel;
	ItemStruct aWitch[WITCH_ITEMS];
	ItemStruct aHeal[20];
	ItemStruct tBoy;
	int nBoyLevel;
	/* the list shown: stextshold's list, stextsval, and the item asked about (stextlhold, stextvhold) */
	int nList, nPos, nHoldRow, nHoldPos, nHoldIdx;
};
std::vector<PlayerStores> &Stores()
{
	static std::vector<PlayerStores> a;
	return a;
}
PlayerStores &StoresOf(unsigned int nPlayerId)
{
	for (PlayerStores &s : Stores())
		if (s.nPlayerId == nPlayerId)
			return s;
	Stores().emplace_back();
	PlayerStores &s = Stores().back();
	memset(&s, 0, sizeof(s));
	s.nPlayerId = nPlayerId;
	/* InitStores: no premium items yet, their level 1, no item for Wirt */
	s.nNumPremium = 0;
	s.nPremiumLevel = 1;
	for (int i = 0; i < SMITH_PREMIUM_ITEMS; i++)
		s.aPremium[i]._itype = ITYPE_NONE;
	s.tBoy._itype = ITYPE_NONE;
	s.nBoyLevel = 0;
	return s;
}

bool HasLists()
{
	return gpEngine->nSize >= (int)(offsetof(IblisEngine, QuestGiveItem) + sizeof(void *)) && gpEngine->QuestMenuText
	    && gpEngine->QuestMenuScroll && gpEngine->QuestGiveItem;
}

/* the player as Diablo's plr[myplr] for the stores' code: his class (a Diablo II class as the Warrior), level and stats */
void SetPlayer(const IblisQuestEvent *pEvent)
{
	PlayerStruct &p = plr[myplr = 0];
	const char *c = pEvent->szPlayerClass ? pEvent->szPlayerClass : "";
	p._pClass = PC_WARRIOR;
	if (strstr(c, "rog") || strstr(c, "Rog"))
		p._pClass = PC_ROGUE;
	else if (strstr(c, "sor") || strstr(c, "Sor"))
		p._pClass = PC_SORCERER;
#ifdef HELLFIRE
	else if (strstr(c, "mon") || strstr(c, "Mon"))
		p._pClass = PC_MONK;
#endif
	p._pLevel = (char)(pEvent->nPlayerLevel > 0 ? pEvent->nPlayerLevel : 1);
	if (gpEngine->ItemUserStat) {
		p._pStrength = gpEngine->ItemUserStat(0);
		p._pMagic = gpEngine->ItemUserStat(1);
		p._pDexterity = gpEngine->ItemUserStat(2);
		p._pGold = gpEngine->ItemUserStat(14);
	}
}

int PlayerGold()
{
	return gpEngine->ItemUserStat ? gpEngine->ItemUserStat(14) : 0;
}

/* stores.cpp PrintStoreItem: the item's powers, then its damage or armour, durability and requirements */
void PrintStoreItem(const ItemStruct *x, int l, int nFlags)
{
	char sstr[128];
	sstr[0] = '\0';
	if (x->_iIdentified) {
		if (x->_iMagical != ITEM_QUALITY_UNIQUE) {
			if (x->_iPrePower != -1) {
				PrintItemPower(x->_iPrePower, (ItemStruct *)x);
				strcat(sstr, tempstr);
			}
		}
		if (x->_iSufPower != -1) {
			PrintItemPower(x->_iSufPower, (ItemStruct *)x);
			if (sstr[0])
				strcat(sstr, ",  ");
			strcat(sstr, tempstr);
		}
	}
	if (x->_iMiscId == IMISC_STAFF && x->_iMaxCharges) {
		sprintf(tempstr, "Charges: %i/%i", x->_iCharges, x->_iMaxCharges);
		if (sstr[0])
			strcat(sstr, ",  ");
		strcat(sstr, tempstr);
	}
	if (sstr[0]) {
		gpEngine->QuestMenuText(l, sstr, 40, nFlags, -1);
		l++;
	}
	sstr[0] = '\0';
	if (x->_iClass == ICLASS_WEAPON)
		sprintf(sstr, "Damage: %i-%i  ", x->_iMinDam, x->_iMaxDam);
	if (x->_iClass == ICLASS_ARMOR)
		sprintf(sstr, "Armor: %i  ", x->_iAC);
	if (x->_iMaxDur != DUR_INDESTRUCTIBLE && x->_iMaxDur) {
		sprintf(tempstr, "Dur: %i/%i,  ", x->_iDurability, x->_iMaxDur);
		strcat(sstr, tempstr);
	} else {
		strcat(sstr, "Indestructible,  ");
	}
	if (x->_itype == ITYPE_MISC)
		sstr[0] = '\0';
	if ((x->_iMinStr + x->_iMinMag + x->_iMinDex) == 0) {
		strcat(sstr, "No required attributes");
	} else {
		strcpy(tempstr, "Required:");
		if (x->_iMinStr)
			sprintf(tempstr, "%s %i Str", tempstr, x->_iMinStr);
		if (x->_iMinMag)
			sprintf(tempstr, "%s %i Mag", tempstr, x->_iMinMag);
		if (x->_iMinDex)
			sprintf(tempstr, "%s %i Dex", tempstr, x->_iMinDex);
		strcat(sstr, tempstr);
	}
	gpEngine->QuestMenuText(l++, sstr, 40, nFlags, -1);
	if (x->_iMagical == ITEM_QUALITY_UNIQUE && x->_iIdentified)
		gpEngine->QuestMenuText(l, "Unique Item", 40, nFlags, -1);
}

/* an item's colour as stores.cpp gives it: blue when magic, red when the player can't use it */
int ItemColour(const ItemStruct &it)
{
	int nColour = 0;
	if (it._iMagical)
		nColour = IBLIS_MENU_BLUE;
	if (!it._iStatFlag)
		nColour = IBLIS_MENU_RED;
	return nColour;
}

/* whether the Darkening can give the item as Diablo's: not a book whose spell 1.0's tables have no book of (its skill
 * waits on the engine, deferred.txt: Telekinesis); Diablo II would make it a book of another spell */
bool Sellable(const ItemStruct &it)
{
	if (it._iMiscId == IMISC_BOOK && it._iSpell > 0) {
		char sz[64];
		snprintf(sz, sizeof(sz), "darkening:book:%s",
		    strcmp(spelldata[it._iSpell].sNameText, "Search") == 0 ? "Search Spell" : spelldata[it._iSpell].sNameText);
		return DarkeningAffixByName(FALSE, sz) != NULL;
	}
	return true;
}

/* the list shown: the places of its items in the store's array, in order (S_ScrollSPBuy skips the premium items'
 * empty places) */
int ListItems(PlayerStores &s, int nList, ItemStruct **ppItems, int *aIdx)
{
	ItemStruct *p = NULL;
	int nMax = 0;
	bool bHoles = false;
	if (nList == STORE_SBUY) {
		p = s.aSmith;
		nMax = SMITH_ITEMS;
	} else if (nList == STORE_SPBUY) {
		p = s.aPremium;
		nMax = SMITH_PREMIUM_ITEMS;
		bHoles = true;
	} else if (nList == STORE_WBUY) {
		p = s.aWitch;
		nMax = WITCH_ITEMS;
	}
	int n = 0;
	for (int i = 0; p && i < nMax; i++) {
		if (p[i]._itype == ITYPE_NONE) {
			if (!bHoles)
				break;
			continue;
		}
		if (!Sellable(p[i]))
			continue;
		if (aIdx)
			aIdx[n] = i;
		n++;
	}
	if (ppItems)
		*ppItems = p;
	return n;
}

/* the item at a place of the list shown, or NULL */
ItemStruct *ListItem(PlayerStores &s, int nPos)
{
	ItemStruct *p = NULL;
	int aIdx[32];
	const int n = ListItems(s, s.nList, &p, aIdx);
	return nPos >= 0 && nPos < n ? &p[aIdx[nPos]] : NULL;
}

/* the list's title (S_StartSBuy, S_StartSPBuy), as StartStore(stextshold) shows it again under the question */
void ShowTitle(PlayerStores &s)
{
	char sz[128];
	if (s.nList == STORE_SPBUY)
		sprintf(sz, "I have these premium items for sale :   Your gold : %i", PlayerGold());
	else
		sprintf(sz, "I have these items for sale :           Your gold : %i", PlayerGold());
	gpEngine->QuestMenuText(1, sz, 0, IBLIS_MENU_CENTRED | IBLIS_MENU_GOLD, -1);
	gpEngine->QuestMenuLine(3, 0, 0, IBLIS_MENU_LINE, -1);
	gpEngine->QuestMenuLine(21, 0, 0, IBLIS_MENU_LINE, -1);
}

/* the menu row each list goes back to in the townsperson's menu (S_SBuyEnter's 12, S_SPBuyEnter's and S_WBuyEnter's
 * 14) */
int BackRow(const PlayerStores &s)
{
	return s.nList == STORE_SBUY ? 12 : 14;
}

/* S_StartSBuy and S_ScrollSBuy, S_StartSPBuy and S_ScrollSPBuy: the title with the player's gold, the lines, four
 * items from stextsval, "Back" (the premium items by their _iIName, magic or not) */
void ShowList(PlayerStores &s, int nSelected)
{
	ItemStruct *pItems = NULL;
	int aIdx[32];
	const int nCount = ListItems(s, s.nList, &pItems, aIdx);
	ShowTitle(s);
	int ls = s.nPos, nDown = 5;
	for (int l = 5; l < 20; l += 4) {
		if (ls < nCount) {
			const ItemStruct &it = pItems[aIdx[ls]];
			const int nColour = ItemColour(it);
			gpEngine->QuestMenuText(l, it._iMagical || s.nList == STORE_SPBUY ? it._iIName : it._iName, 20,
			    IBLIS_MENU_CHOOSABLE | nColour, it._iIvalue);
			PrintStoreItem(&it, l + 1, nColour);
			nDown = l;
			ls++;
		}
	}
	gpEngine->QuestMenuLine(22, "darkening:ui:stores.S_StartSBuy.1", 0, IBLIS_MENU_CENTRED | IBLIS_MENU_LOWER, -1);
	gpEngine->QuestMenuScroll(5, nDown, s.nPos, nCount);
	gpEngine->QuestMenuShow(MENU_SBUY, 1, nSelected);
}

/* S_StartConfirm: the list's title and lines, the item, the question, Yes and No */
void ShowConfirm(PlayerStores &s)
{
	const ItemStruct *pItem = ListItem(s, s.nHoldIdx);
	if (!pItem)
		return;
	const ItemStruct &it = *pItem;
	ShowTitle(s);
	int nColour = 0;
	if (it._iMagical != ITEM_QUALITY_NORMAL)
		nColour = IBLIS_MENU_BLUE;
	if (!it._iStatFlag)
		nColour = IBLIS_MENU_RED;
	gpEngine->QuestMenuText(8, it._iMagical != ITEM_QUALITY_NORMAL ? it._iIName : it._iName, 20, nColour, it._iIvalue);
	PrintStoreItem(&it, 9, nColour);
	gpEngine->QuestMenuLine(15, "darkening:ui:stores.S_StartConfirm.2", 0, IBLIS_MENU_CENTRED, -1);
	gpEngine->QuestMenuLine(18, "darkening:ui:stores.S_StartConfirm.6", 0, IBLIS_MENU_CENTRED | IBLIS_MENU_CHOOSABLE, -1);
	gpEngine->QuestMenuLine(20, "darkening:ui:stores.S_StartConfirm.7", 0, IBLIS_MENU_CENTRED | IBLIS_MENU_CHOOSABLE, -1);
	gpEngine->QuestMenuShow(MENU_CONFIRM, 1, -1);
}

/* S_StartNoMoney, S_StartNoRoom */
void ShowNo(PlayerStores &s, int nMenu)
{
	ShowTitle(s);
	gpEngine->QuestMenuLine(14, nMenu == MENU_NOMONEY ? "darkening:ui:stores.S_StartNoMoney.0" : "darkening:ui:stores.S_StartNoRoom.0", 0,
	    IBLIS_MENU_CENTRED | IBLIS_MENU_CHOOSABLE, -1);
	gpEngine->QuestMenuShow(nMenu, 1, 14);
}

/* the list again as it was before the question (stextsel = stextlhold, stextsval = stextvhold) */
void BackToList(PlayerStores &s)
{
	s.nPos = s.nHoldPos;
	ShowList(s, s.nHoldRow);
}

/* the number SaveItemPower drew (RndPL(param1, param2)) for an affix's power, read back from the item's fields; for a
 * curse turned round (param1 + param2 - r), as the Darkening's curse rows run from the worst to the least. False for
 * a power with no draw (its row's values are fixed) */
bool PowerRoll(const ItemStruct &it, const PLStruct &pl, int *pnValue)
{
	int r = 0;
	bool bCurse = false;
	switch (pl.PLPower) {
	case IPL_TOHIT: r = it._iPLToHit; break;
	case IPL_TOHIT_CURSE: r = -it._iPLToHit; bCurse = true; break;
	case IPL_DAMP: r = it._iPLDam; break;
	case IPL_DAMP_CURSE: r = -it._iPLDam; bCurse = true; break;
#ifdef HELLFIRE
	case IPL_DOPPELGANGER:
#endif
	case IPL_TOHIT_DAMP: r = it._iPLDam; break;   /* the to-hit's own draw (r2) isn't sent: the row's to-hit follows the damage */
	case IPL_TOHIT_DAMP_CURSE: r = -it._iPLDam; bCurse = true; break;
	case IPL_ACP: r = it._iPLAC; break;
	case IPL_ACP_CURSE: r = -it._iPLAC; bCurse = true; break;
	case IPL_FIRERES: r = it._iPLFR; break;
	case IPL_LIGHTRES: r = it._iPLLR; break;
	case IPL_MAGICRES: r = it._iPLMR; break;
	case IPL_ALLRES: r = it._iPLFR; break;
	case IPL_SPLLVLADD: r = it._iSplLvlAdd; break;
	case IPL_STR: r = it._iPLStr; break;
	case IPL_STR_CURSE: r = -it._iPLStr; bCurse = true; break;
	case IPL_MAG: r = it._iPLMag; break;
	case IPL_MAG_CURSE: r = -it._iPLMag; bCurse = true; break;
	case IPL_DEX: r = it._iPLDex; break;
	case IPL_DEX_CURSE: r = -it._iPLDex; bCurse = true; break;
	case IPL_VIT: r = it._iPLVit; break;
	case IPL_VIT_CURSE: r = -it._iPLVit; bCurse = true; break;
	case IPL_ATTRIBS: r = it._iPLStr; break;
	case IPL_ATTRIBS_CURSE: r = -it._iPLStr; bCurse = true; break;
	case IPL_GETHIT: r = -it._iPLGetHit; break;
	case IPL_GETHIT_CURSE: r = it._iPLGetHit; bCurse = true; break;
	case IPL_LIFE: r = it._iPLHP / 64; break;
	case IPL_LIFE_CURSE: r = -it._iPLHP / 64; bCurse = true; break;
	case IPL_MANA: r = it._iPLMana / 64; break;
	case IPL_MANA_CURSE: r = -it._iPLMana / 64; bCurse = true; break;
	case IPL_DAMMOD: r = it._iPLDamMod; break;
#ifndef HELLFIRE
	case IPL_TARGAC: r = it._iPLEnAc; break;
#endif
	case IPL_DUR:
	case IPL_DUR_CURSE: {   /* r2 = r * the base's durability / 100: the smallest r that gives the item's */
		const int nBase = AllItemsList[it.IDidx].iDurability;
		const int nDiff = pl.PLPower == IPL_DUR ? it._iMaxDur - nBase : nBase - it._iMaxDur;
		r = pl.PLParam2;
		for (int k = pl.PLParam1; k <= pl.PLParam2; k++)
			if (nBase > 0 && k * nBase / 100 >= nDiff) {
				r = k;
				break;
			}
		bCurse = pl.PLPower == IPL_DUR_CURSE;
		break;
	}
	default:
		return false;
	}
	if (pl.PLParam1 == pl.PLParam2)
		return false;
	if (r < pl.PLParam1)
		r = pl.PLParam1;
	if (r > pl.PLParam2)
		r = pl.PLParam2;
	*pnValue = bCurse ? pl.PLParam1 + pl.PLParam2 - r : r;
	return true;
}

/* the item's prefix or suffix (GetItemPower's: its power, and its name in _iIName, "<prefix> <name>" or "<name> of
 * <suffix>"), as its row's key in the Darkening's tables and the draw; NULL when it has none, or when the tables don't
 * hold its row yet (*pbMissing then) */
const char *FindAffix(const ItemStruct &it, bool bPrefix, int *aRoll, bool *pbMissing)
{
	const int nPower = bPrefix ? it._iPrePower : it._iSufPower;
	if (nPower == IPL_INVALID)
		return NULL;
	const PLStruct *pTable = bPrefix ? PL_Prefix : PL_Suffix;
	int nFound = -1;
	for (int j = 0; pTable[j].PLPower != IPL_INVALID; j++) {
		const PLStruct &pl = pTable[j];
		if (pl.PLPower != nPower)
			continue;
		const size_t n = strlen(pl.PLName);
		bool bName;
		if (bPrefix) {
			bName = strncmp(it._iIName, pl.PLName, n) == 0 && it._iIName[n] == ' ';
		} else {
			const size_t m = strlen(it._iIName);
			bName = m > n + 4 && strcmp(it._iIName + m - n, pl.PLName) == 0 && strncmp(it._iIName + m - n - 4, " of ", 4) == 0;
		}
		if (bName) {
			nFound = j;
			break;
		}
	}
	if (nFound < 0) {
		*pbMissing = true;
		return NULL;
	}
	int v = 0;
	if (PowerRoll(it, pTable[nFound], &v)) {
		aRoll[0] = v;
		aRoll[1] = pTable[nFound].PLParam1;
		aRoll[2] = pTable[nFound].PLParam2;
	}
	const char *szKey = DarkeningAffixKey(bPrefix, nFound);
	if (!szKey)
		*pbMissing = true;
	return szKey;
}

/* SmithBuyItem, SmithBuyPItem: the gold taken, the item put in his inventory; the basic list closed up, a premium
 * item's place made again (SpawnPremium) */
bool BuyItem(PlayerStores &s, const IblisQuestEvent *pEvent)
{
	ItemStruct *pItems = NULL;
	int aIdx[32];
	const int nCount = ListItems(s, s.nList, &pItems, aIdx);
	if (s.nHoldIdx < 0 || s.nHoldIdx >= nCount)
		return false;
	const int nPlace = aIdx[s.nHoldIdx];
	ItemStruct &it = pItems[nPlace];
	IblisGiveItem tItem;
	memset(&tItem, 0, sizeof(tItem));
	tItem.nSize = sizeof(tItem);
	tItem.szItem = DarkeningItemCode(it.IDidx);
	tItem.nItemLevel = it._iCreateInfo & CF_LEVEL;
	tItem.nQuality = it._iMagical == ITEM_QUALITY_MAGIC ? IBLIS_QUALITY_MAGIC : IBLIS_QUALITY_NORMAL;
	bool bMissing = false;
	if (tItem.nQuality == IBLIS_QUALITY_MAGIC) {
		tItem.szPrefix = FindAffix(it, true, tItem.aPrefixRoll, &bMissing);
		tItem.szSuffix = FindAffix(it, false, tItem.aSuffixRoll, &bMissing);
		if (!tItem.szPrefix && !tItem.szSuffix)
			tItem.nQuality = IBLIS_QUALITY_NORMAL;   /* its powers' rows wait on the engine (deferred.txt): the base alone */
	}
	static char szSpell[64];
	if (it._iMiscId == IMISC_STAFF && it._iSpell > 0 && it._iMaxCharges > 0) {
		/* GetStaffSpell's spell and charges: the Darkening's skill, at level 1 (as the drop's staves) */
		snprintf(szSpell, sizeof(szSpell), "darkening:%s", spelldata[it._iSpell].sNameText);
		tItem.szChargedSkill = szSpell;
		tItem.nChargedLevel = 1;
		tItem.nCharges = it._iCharges;
		tItem.nMaxCharges = it._iMaxCharges;
	} else if (it._iMiscId == IMISC_BOOK && it._iSpell > 0) {
		/* the Darkening's books are magic, their suffix the spell (tools/engine_pack.py book_suffixes, as the drop's) */
		snprintf(szSpell, sizeof(szSpell), "darkening:book:%s",
		    strcmp(spelldata[it._iSpell].sNameText, "Search") == 0 ? "Search Spell" : spelldata[it._iSpell].sNameText);
		tItem.szPrefix = NULL;
		tItem.szSuffix = DarkeningAffixByName(FALSE, szSpell);   /* NULL: no book of that spell in 1.0's tables */
		tItem.nQuality = tItem.szSuffix ? IBLIS_QUALITY_MAGIC : IBLIS_QUALITY_NORMAL;
		if (!tItem.szSuffix)
			bMissing = true;
	}
	tItem.bIdentified = TRUE;   /* a store's items are known (SpawnSmith's, SpawnWitch's _iIdentified) */
	char szLine[256];
	if (!tItem.szItem) {
		snprintf(szLine, sizeof(szLine), "stores: %s: %s (index %d) has no base here", pEvent->szPlayerName, it._iName, it.IDidx);
		gpEngine->Log(szLine);
		return false;
	}
	if (!gpEngine->QuestGiveItem(&tItem)) {
		ShowNo(s, MENU_NOROOM);   /* S_StartNoRoom, after the question here (the engine places the item) */
		return true;
	}
	const int nPrice = it._iIvalue;
	gpEngine->UserAddStat(14, -nPrice);   /* TakePlrsMoney */
	snprintf(szLine, sizeof(szLine), "stores: %s bought %s (%s, level %d, prefix %s %d of %d-%d, suffix %s %d of %d-%d%s%s%s) for %d gold",
	    pEvent->szPlayerName, it._iMagical || s.nList == STORE_SPBUY ? it._iIName : it._iName, tItem.szItem, tItem.nItemLevel,
	    tItem.szPrefix ? tItem.szPrefix : "-", tItem.aPrefixRoll[0], tItem.aPrefixRoll[1], tItem.aPrefixRoll[2],
	    tItem.szSuffix ? tItem.szSuffix : "-", tItem.aSuffixRoll[0], tItem.aSuffixRoll[1], tItem.aSuffixRoll[2],
	    bMissing ? ", a power left out: its row waits on the engine" : "", tItem.szChargedSkill ? ", charges of " : "",
	    tItem.szChargedSkill ? tItem.szChargedSkill : "", nPrice);
	gpEngine->Log(szLine);
	if (s.nList == STORE_SPBUY) {
		s.aPremium[nPlace]._itype = ITYPE_NONE;
		s.nNumPremium--;
		SetPlayer(pEvent);
		memcpy(premiumitem, s.aPremium, sizeof(premiumitem));
		numpremium = s.nNumPremium;
		premiumlevel = s.nPremiumLevel;
#ifdef HELLFIRE
		SpawnPremium(myplr);
#else
		SpawnPremium(plr[myplr]._pLevel);
#endif
		memcpy(s.aPremium, premiumitem, sizeof(premiumitem));
		s.nNumPremium = numpremium;
		s.nPremiumLevel = premiumlevel;
	} else if (s.nList == STORE_WBUY && nPlace < 3) {
		/* WitchBuyItem: the first three (the mana potions and the town portal scroll) are always there */
	} else {   /* the store's array closed up (an item not shown, as a book Sellable leaves out, keeps its turn) */
		const int nLen = s.nList == STORE_WBUY ? WITCH_ITEMS : SMITH_ITEMS;
		int i = nPlace;
		for (; i + 1 < nLen && pItems[i + 1]._itype != ITYPE_NONE; i++)
			pItems[i] = pItems[i + 1];
		pItems[i]._itype = ITYPE_NONE;
	}
	s.nPos = 0;   /* StartStore(stextshold): the list from its start */
	ShowList(s, -1);
	return true;
}

} // namespace

/* stores.cpp SetupTownStores, each time the player comes into town: Griswold's, Adria's, Pepin's and Wirt's items made
 * again, the premium items kept and the empty places filled, from the deepest dungeon level he has been in
 * (_pLvlVisited, single player's rule) */
extern "C" void StoresSetupTown(const IblisQuestEvent *pEvent, int nDeepest)
{
	PlayerStores &s = StoresOf(pEvent->nPlayerId);
	SetPlayer(pEvent);
	SetRndSeed((int)(glSeedTbl[0] * GetTickCount()));
	int l = nDeepest + 2;
	if (l < 6)
		l = 6;
	if (l > 16)
		l = 16;
	memcpy(smithitem, s.aSmith, sizeof(smithitem));
	memcpy(premiumitem, s.aPremium, sizeof(premiumitem));
	numpremium = s.nNumPremium;
	premiumlevel = s.nPremiumLevel;
	memcpy(witchitem, s.aWitch, sizeof(witchitem));
	memcpy(healitem, s.aHeal, sizeof(healitem));
	boyitem = s.tBoy;
	boylevel = s.nBoyLevel;
	SpawnStoreGold();
	SpawnSmith(l);
	SpawnWitch(l);
	SpawnHealer(l);
	SpawnBoy(plr[myplr]._pLevel);
#ifdef HELLFIRE
	SpawnPremium(myplr);
#else
	SpawnPremium(plr[myplr]._pLevel);
#endif
	memcpy(s.aSmith, smithitem, sizeof(smithitem));
	memcpy(s.aPremium, premiumitem, sizeof(premiumitem));
	s.nNumPremium = numpremium;
	s.nPremiumLevel = premiumlevel;
	memcpy(s.aWitch, witchitem, sizeof(witchitem));
	memcpy(s.aHeal, healitem, sizeof(healitem));
	s.tBoy = boyitem;
	s.nBoyLevel = boylevel;
	s.bMade = true;
	int nSmith = 0;
	while (nSmith < SMITH_ITEMS && s.aSmith[nSmith]._itype != ITYPE_NONE)
		nSmith++;
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "stores: %s came into town (deepest level %d, store level %d): Griswold has %d items, the first %s for %d",
	    pEvent->szPlayerName, nDeepest, l, nSmith, nSmith ? s.aSmith[0]._iName : "-", nSmith ? s.aSmith[0]._iIvalue : 0);
	gpEngine->Log(szLine);
}

/* a choice in a townsperson's menu (nTownMenu: Diablo's talk_id, 1 Griswold, 6 Adria; 0 in one of the stores' own
 * menus), or in one of the stores' own menus: true when the stores took it */
extern "C" bool StoresMenu(const IblisQuestEvent *pEvent, int nTownMenu, int nMenu, int nRow, void (*pfnBack)(int nSelected))
{
	if (!HasLists())
		return false;
	PlayerStores &s = StoresOf(pEvent->nPlayerId);
	int nList = -1;
	if (nTownMenu == 1 && (nRow == 12 || nRow == 14))   /* S_SmithEnter: "Buy basic items", "Buy premium items" */
		nList = nRow == 12 ? STORE_SBUY : STORE_SPBUY;
	else if (nTownMenu == 6 && nRow == 14)   /* S_WitchEnter: "Buy items" */
		nList = STORE_WBUY;
	if (nList >= 0) {
		if (!s.bMade)
			StoresSetupTown(pEvent, 0);
		SetPlayer(pEvent);
		s.nList = nList;
		s.nPos = 0;
		if (ListItems(s, s.nList, NULL, NULL) <= 0) {   /* StartStore: an empty list isn't shown, the smith's menu is */
			pfnBack(nRow);
			return true;
		}
		ShowList(s, -1);
		return true;
	}
	if (nMenu == MENU_SBUY) {
		const int nCount = ListItems(s, s.nList, NULL, NULL);
		const int nMax = nCount - 4 > 0 ? nCount - 4 : 0;   /* stextsmax */
		switch (nRow) {
		case IBLIS_MENU_SCROLL_UP:
			if (s.nPos > 0)
				s.nPos--;
			ShowList(s, -2);
			return true;
		case IBLIS_MENU_SCROLL_DOWN:
			if (s.nPos < nMax)
				s.nPos++;
			ShowList(s, -2);
			return true;
		case IBLIS_MENU_SCROLL_PAGE_UP:
			s.nPos = s.nPos - 4 < 0 ? 0 : s.nPos - 4;
			ShowList(s, -2);
			return true;
		case IBLIS_MENU_SCROLL_PAGE_DOWN:
			s.nPos = s.nPos + 4 > nMax ? nMax : s.nPos + 4;
			ShowList(s, -2);
			return true;
		case 22:
		case -1:   /* S_SBuyEnter's and S_SPBuyEnter's "Back", STextESC: Griswold's menu, the list's row chosen */
			pfnBack(BackRow(s));
			return true;
		}
		if (nRow < 5 || nRow > 20)
			return true;
		/* S_SBuyEnter, S_SPBuyEnter */
		s.nHoldRow = nRow;
		s.nHoldPos = s.nPos;
		s.nHoldIdx = s.nPos + ((nRow - 5) >> 2);
		const ItemStruct *pItem = ListItem(s, s.nHoldIdx);
		if (!pItem)
			return true;
		if (PlayerGold() < pItem->_iIvalue)
			ShowNo(s, MENU_NOMONEY);
		else
			ShowConfirm(s);
		return true;
	}
	if (nMenu == MENU_CONFIRM) {   /* S_ConfirmEnter, STextESC */
		if (nRow == 18 && BuyItem(s, pEvent))
			return true;
		BackToList(s);
		return true;
	}
	if (nMenu == MENU_NOMONEY || nMenu == MENU_NOROOM) {   /* S_NoMoneyEnter, S_NoRoomEnter, STextESC */
		BackToList(s);
		return true;
	}
	return false;
}
