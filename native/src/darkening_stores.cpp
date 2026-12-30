/* Diablo's stores (Devilution stores.cpp), on Iblis-Engine's store box (0154, its lists 0180) and its QuestGiveItem
 * (0181; the item whole since 0187): what each townsperson has for sale is made by Devilution's own items.cpp (SpawnSmith ... SpawnPremium, from
 * SetupTownStores each time the player comes into town), kept per player, shown as stores.cpp shows it, and bought as
 * stores.cpp sells it (the gold taken, the item put in his inventory), and his items bought back as Griswold and Adria
 * buy them (Iblis-Engine 0198), repaired, recharged and identified (0301); Pepin's potions and Wirt's offer too.
 *
 * Differences from Diablo: the player's strength, magic and dexterity that make an item red are his base ones (Diablo's
 * count his items); whether the item fits his inventory is known when it is put there, so "no room" shows after "Yes"
 * rather than before the question; the item goes where Diablo II puts a bought item, not where StoreAutoPlace would. A
 * magic item is the Darkening's affix rows with the numbers Diablo drew for it, each scaled from Diablo's range to the
 * row's; where Diablo draws two numbers for one power (TOHIT_DAMP's to-hit beside its damage), the row's to-hit follows
 * the damage's draw. */
#include "all.h"
#include "IblisModApi.h"
#include "strength.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

extern const IblisEngine *gpEngine;
extern "C" const char *DarkeningItemCode(int nIndex);   // darkening_native.cpp: Diablo's item index as the base's code
extern "C" const char *DarkeningUniqueRow(const char *szName);   // darkening_native.cpp: a unique of Diablo's as its row's name
extern "C" const char *DarkeningAffixKey(int bPrefix, int nIndex);   // darkening_native.cpp: Diablo's affix as its row's key
extern "C" const char *DarkeningAffixByName(int bPrefix, const char *szKey);   // darkening_native.cpp: NULL when no row
extern "C" int DarkeningStockItem(IblisMonsterDrop *pDrop, int idx, int nClass, int nLevel, int nDlvl, int nDifficulty, int nQuality);
extern "C" int DarkeningAdriaBrews(unsigned int nPlayerId, int nDifficulty);   // darkening_quests.cpp
extern "C" int DarkeningGambleBase(int nLevel, int nType);   // both darkening_native.cpp
int PLVal(int pv, int p1, int p2, int minv, int maxv);   // items.cpp (no header declares it)
extern "C" ItemStruct dki_item[];   // items.cpp's item[] (src/items_names.h renames it; GetItemAttrs and SaveItemPower fill it)

namespace {

/* stores.cpp's menus as the store box's: Diablo's talk_id for the lists the Darkening shows */
enum { MENU_SBUY = 300, MENU_CONFIRM, MENU_NOMONEY, MENU_NOROOM, MENU_IDSHOW, MENU_BBOY };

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
	/* the sell list (storehold, storehidx): the items made again as Diablo's, and the engine's ids */
	ItemStruct aSell[49];
	unsigned int aSellId[48];
	int nSell;
	/* Wirt's item as S_StartBBoy and the question show it, at his price */
	ItemStruct tHold;
};

/* The shops of the classes as Diablo II classes (docs/CLASS_TREES.md): the same stock as Diablo's for Griswold, Adria and
 * Pepin, on Diablo II's strength, sold in Diablo II's trade window at its prices, with selling and Griswold's repairs there
 * too (Iblis-Engine 0290); and gambling at Wirt. A thing for sale as the engine makes it, always the same from its seed. */
struct StockItem {
	int nTowner;   /* Diablo's talk_id: 1 Griswold, 2 Pepin, 6 Adria, 8 Wirt */
	bool bPremium, bAlways, bGone;
	int nLevel, nQuality, nChargedLevel, nCharges;
	std::string sItem, sPrefix, sSuffix, sUnique, sSkill;
	unsigned int nSeed;
};
struct PlayerStock {
	bool bMade = false;
	int nDlvl = 6;
	std::vector<StockItem> aItems;
};
std::map<unsigned int, PlayerStock> &Stocks()
{
	static std::map<unsigned int, PlayerStock> a;
	return a;
}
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

/* a list of the player's own items (storehold): to sell, repair, recharge or identify */
bool IsHold(int nList)
{
	return nList == STORE_SSELL || nList == STORE_WSELL || nList == STORE_SREPAIR || nList == STORE_WRECHARGE
	    || nList == STORE_SIDENTIFY;
}
bool IsHold(const PlayerStores &s)
{
	return IsHold(s.nList);
}

bool HasRecharge()
{
	return gpEngine->nSize >= (int)(offsetof(IblisEngine, UserRechargeItem) + sizeof(void *)) && gpEngine->UserRechargeItem;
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
	} else if (nList == STORE_HBUY) {
		p = s.aHeal;
		nMax = 20;
	} else if (IsHold(nList)) {
		p = s.aSell;
		nMax = 48;
	}
	int n = 0;
	for (int i = 0; p && i < nMax; i++) {
		if (p[i]._itype == ITYPE_NONE) {
			if (!bHoles)
				break;
			continue;
		}
		if ((nList == STORE_SBUY || nList == STORE_SPBUY || nList == STORE_WBUY || nList == STORE_HBUY) && !Sellable(p[i]))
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
	if (s.nList == STORE_BBOY)
		return s.tHold._itype != ITYPE_NONE ? &s.tHold : NULL;
	ItemStruct *p = NULL;
	int aIdx[64];
	const int n = ListItems(s, s.nList, &p, aIdx);
	return nPos >= 0 && nPos < n ? &p[aIdx[nPos]] : NULL;
}

bool IsSell(const PlayerStores &s)
{
	return s.nList == STORE_SSELL || s.nList == STORE_WSELL;
}

/* an item's name in a list (S_ScrollSBuy's, S_ScrollSPBuy's, S_ScrollSSell's) and in the question (S_StartConfirm's) */
const char *ListName(const PlayerStores &s, const ItemStruct &it, bool bConfirm)
{
	if (IsHold(s))   /* S_ScrollSSell; S_StartConfirm's idprint (an unidentified magic item by its base's name) */
		return it._iMagical != ITEM_QUALITY_NORMAL && it._iIdentified ? it._iIName : it._iName;
	if (bConfirm)
		return it._iMagical != ITEM_QUALITY_NORMAL ? it._iIName : it._iName;
	return it._iMagical || s.nList == STORE_SPBUY ? it._iIName : it._iName;
}

/* the list's title (S_StartSBuy, S_StartSPBuy), as StartStore(stextshold) shows it again under the question */
void ShowTitle(PlayerStores &s)
{
	char sz[128];
	if (s.nList == STORE_SPBUY)
		sprintf(sz, "I have these premium items for sale :   Your gold : %i", PlayerGold());
	else if (IsSell(s) && s.nSell == 0)
		sprintf(sz, "You have nothing I want.            Your gold : %i", PlayerGold());
	else if (IsSell(s))
		sprintf(sz, "Which item is for sale?            Your gold : %i", PlayerGold());
	else if (s.nList == STORE_BBOY)   /* S_StartBBoy */
		sprintf(sz, "I have this item for sale :           Your gold : %i", PlayerGold());
	else if (s.nList == STORE_SREPAIR)   /* S_StartSRepair */
		sprintf(sz, s.nSell ? "Repair which item?            Your gold : %i" : "You have nothing to repair.            Your gold : %i",
		    PlayerGold());
	else if (s.nList == STORE_WRECHARGE)   /* S_StartWRecharge */
		sprintf(sz, s.nSell ? "Recharge which item?            Your gold : %i" : "You have nothing to recharge.            Your gold : %i",
		    PlayerGold());
	else if (s.nList == STORE_SIDENTIFY)   /* S_StartSIdentify */
		sprintf(sz, s.nSell ? "Identify which item?            Your gold : %i" : "You have nothing to identify.            Your gold : %i",
		    PlayerGold());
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
	if (s.nList == STORE_SREPAIR || s.nList == STORE_WRECHARGE)   /* S_SRepairEnter's, S_WRechargeEnter's 18 */
		return 18;
	if (s.nList == STORE_SIDENTIFY)   /* S_SIDEnter's 14 */
		return 14;
	if (s.nList == STORE_HBUY)   /* S_HBuyEnter's 16 (Hellfire's "Leave Healer's home"; 1.09's "Buy items") */
		return 16;
	return IsSell(s) ? 16 : s.nList == STORE_SBUY ? 12 : 14;
}

/* S_StartSBuy and S_ScrollSBuy, S_StartSPBuy and S_ScrollSPBuy: the title with the player's gold, the lines, four
 * items from stextsval, "Back" (the premium items by their _iIName, magic or not) */
void ShowList(PlayerStores &s, int nSelected)
{
	ItemStruct *pItems = NULL;
	int aIdx[64];
	const int nCount = ListItems(s, s.nList, &pItems, aIdx);
	ShowTitle(s);
	int ls = s.nPos, nDown = 5;
	for (int l = 5; l < 20; l += 4) {
		if (ls < nCount) {
			const ItemStruct &it = pItems[aIdx[ls]];
			const int nColour = ItemColour(it);
			gpEngine->QuestMenuText(l, ListName(s, it, false), 20,
			    IBLIS_MENU_CHOOSABLE | nColour, it._iIvalue);
			PrintStoreItem(&it, l + 1, nColour);
			nDown = l;
			ls++;
		}
	}
	/* the sell lists' "Back" is choosable (S_StartSSell's AddSText(..., TRUE)); an empty one doesn't scroll */
	gpEngine->QuestMenuLine(22, "darkening:ui:stores.S_StartSBuy.1", 0,
	    IBLIS_MENU_CENTRED | IBLIS_MENU_LOWER | (IsHold(s) ? IBLIS_MENU_CHOOSABLE : 0), -1);
	if (nCount > 0)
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
	gpEngine->QuestMenuText(8, ListName(s, it, true), 20, nColour, it._iIvalue);
	PrintStoreItem(&it, 9, nColour);
	/* S_StartConfirm's question for the list */
	const char *szQuestion = s.nList == STORE_BBOY ? "darkening:ui:stores.S_StartConfirm.0"
	    : IsSell(s) ? "darkening:ui:stores.S_StartConfirm.4"
	    : s.nList == STORE_SREPAIR     ? "darkening:ui:stores.S_StartConfirm.5"
	    : s.nList == STORE_WRECHARGE   ? "darkening:ui:stores.S_StartConfirm.3"
	    : s.nList == STORE_SIDENTIFY   ? "darkening:ui:stores.S_StartConfirm.1"
	                                   : "darkening:ui:stores.S_StartConfirm.2";
	gpEngine->QuestMenuLine(15, szQuestion, 0, IBLIS_MENU_CENTRED, -1);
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

void ShowBBoy(PlayerStores &s);

/* the list again as it was before the question (stextsel = stextlhold, stextsval = stextvhold) */
void BackToList(PlayerStores &s)
{
	if (s.nList == STORE_BBOY) {   /* StartStore(STORE_BBOY), stextsel 10 */
		ShowBBoy(s);
		return;
	}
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
	int aIdx[64];
	int nCount = ListItems(s, s.nList, &pItems, aIdx);
	int nPlace = 0;
	if (s.nList == STORE_BBOY) {   /* BoyBuyItem: his item, at the price S_BBuyEnter set */
		pItems = &s.tHold;
		nCount = s.tHold._itype != ITYPE_NONE ? 1 : 0;
		s.nHoldIdx = 0;
	} else if (s.nHoldIdx >= 0 && s.nHoldIdx < nCount)
		nPlace = aIdx[s.nHoldIdx];
	if (s.nHoldIdx < 0 || s.nHoldIdx >= nCount)
		return false;
	ItemStruct &it = pItems[nPlace];
	IblisGiveItem tItem;
	memset(&tItem, 0, sizeof(tItem));
	tItem.nSize = sizeof(tItem);
	tItem.szItem = DarkeningItemCode(it.IDidx);
	tItem.nItemLevel = it._iCreateInfo & CF_LEVEL;
	if (Strength().bOn)   /* Diablo's affixes have Diablo II's levels there: high enough to keep those he stocked */
		tItem.nItemLevel = 99;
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
	} else if (s.nList == STORE_BBOY) {   /* BoyBuyItem: boyitem gone; StartStore(STORE_BOY) */
		s.tBoy._itype = ITYPE_NONE;
		s.tHold._itype = ITYPE_NONE;
		return true;
	} else if (s.nList == STORE_WBUY && nPlace < 3) {
		/* WitchBuyItem: the first three (the mana potions and the town portal scroll) are always there */
	} else if (s.nList == STORE_HBUY && nPlace < 2) {
		/* HealerBuyItem, one player: the first two (the healing potions) are always there */
	} else {   /* the store's array closed up (an item not shown, as a book Sellable leaves out, keeps its turn) */
		const int nLen = s.nList == STORE_WBUY ? WITCH_ITEMS : s.nList == STORE_HBUY ? 20 : SMITH_ITEMS;
		int i = nPlace;
		for (; i + 1 < nLen && pItems[i + 1]._itype != ITYPE_NONE; i++)
			pItems[i] = pItems[i + 1];
		pItems[i]._itype = ITYPE_NONE;
	}
	s.nPos = 0;   /* StartStore(stextshold): the list from its start */
	ShowList(s, -1);
	return true;
}

/* S_StartBBoy: Wirt's item, at his price (Hellfire's a quarter less than its value, 1.09's half more), and "Leave" */
void ShowBBoy(PlayerStores &s)
{
	s.nList = STORE_BBOY;
	s.tHold = s.tBoy;
#ifdef HELLFIRE
	s.tHold._iIvalue -= s.tHold._iIvalue >> 2;
#else
	s.tHold._iIvalue += s.tHold._iIvalue >> 1;
#endif
	const ItemStruct &it = s.tHold;
	ShowTitle(s);
	int nColour = 0;
	if (it._iMagical != ITEM_QUALITY_NORMAL)
		nColour = IBLIS_MENU_BLUE;
	if (!it._iStatFlag)
		nColour = IBLIS_MENU_RED;
	gpEngine->QuestMenuText(10, it._iMagical != ITEM_QUALITY_NORMAL ? it._iIName : it._iName, 20, IBLIS_MENU_CHOOSABLE | nColour,
	    it._iIvalue);
	PrintStoreItem(&it, 11, nColour);
	gpEngine->QuestMenuLine(22, "darkening:ui:stores.S_StartBBoy.1", 0, IBLIS_MENU_CENTRED | IBLIS_MENU_LOWER | IBLIS_MENU_CHOOSABLE, -1);
	gpEngine->QuestMenuShow(MENU_BBOY, 1, 10);
}

/* S_StartNoMoney from Wirt's menu (StartStore(STORE_BOY), its title kept, ClearSText(5, 23)) */
void ShowBoyNoMoney()
{
	gpEngine->QuestMenuLine(2, "darkening:ui:stores.S_StartBoy.0", 0, IBLIS_MENU_CENTRED | IBLIS_MENU_GOLD, -1);
	gpEngine->QuestMenuLine(14, "darkening:ui:stores.S_StartNoMoney.0", 0, IBLIS_MENU_CENTRED | IBLIS_MENU_CHOOSABLE, -1);
	gpEngine->QuestMenuShow(MENU_NOMONEY, 0, 14);
}

/* ---- selling (stores.cpp S_StartSSell, S_StartWSell, StoreSellItem): the player's items, each made again as Diablo's
 * ItemStruct from what the engine tells of it (UserItemInfo, Iblis-Engine 0192), so its name, price and lines are
 * Diablo's ---- */

bool HasSell()
{
	return gpEngine->nSize >= (int)(offsetof(IblisEngine, UserGoldRoom) + sizeof(void *)) && gpEngine->UserItemInfo
	    && gpEngine->UserGoldRoom && gpEngine->UserItems && gpEngine->UserTargetItem && gpEngine->SkillDestroyItem
	    && gpEngine->UserGold;
}

/* a base's code as Diablo's item index (DarkeningItemCode's reverse): of the indexes sharing the code, the first one
 * that drops or is sold (not IDROP_NEVER, a starting item), else the first. The starting items have rows of their own
 * (the starting Scroll of Identify, at 200 gold, is d1a; the one Adria sells, at 100, d5e) */
int DiabloIndexOf(const char *szCode)
{
	int nFirst = -1;
	for (int i = 0; szCode && AllItemsList[i].iLoc != ILOC_INVALID; i++) {
		const char *c = DarkeningItemCode(i);
		if (!c || _stricmp(c, szCode) != 0)
			continue;
		if (AllItemsList[i].iRnd != IDROP_NEVER)
			return i;
		if (nFirst < 0)
			nFirst = i;
	}
	return nFirst;
}

/* an affix's row key back to Diablo's PL_Prefix or PL_Suffix index (DarkeningAffixKey's reverse), or -1 */
int AffixIndexOf(bool bPrefix, const char *szKey)
{
	const PLStruct *pTable = bPrefix ? PL_Prefix : PL_Suffix;
	for (int j = 0; szKey && *szKey && pTable[j].PLPower != IPL_INVALID; j++) {
		const char *k = DarkeningAffixKey(bPrefix, j);
		if (k && _stricmp(k, szKey) == 0)
			return j;
	}
	return -1;
}

/* a Diablo spell by the Darkening's skill (its skills.txt row), or by a book suffix's key */
int SpellOfSkill(int nSkillId)
{
	if (!gpEngine->SkillIdByName || nSkillId < 0)
		return -1;
	char sz[64];
	for (int s = 1; s < MAX_SPELLS; s++) {
		snprintf(sz, sizeof(sz), "darkening:%s", spelldata[s].sNameText);
		if (gpEngine->SkillIdByName(sz) == nSkillId)
			return s;
	}
	return -1;
}
int SpellOfBook(const char *szKey)
{
	char sz[64];
	for (int s = 1; szKey && s < MAX_SPELLS; s++) {
		snprintf(sz, sizeof(sz), "darkening:book:%s", strcmp(spelldata[s].sNameText, "Search") == 0 ? "Search Spell" : spelldata[s].sNameText);
		if (_stricmp(sz, szKey) == 0)
			return s;
	}
	return -1;
}

/* the number Diablo drew for an affix (RndPL), from the value the item has of the row's first mod that has a range:
 * the engine scaled Diablo's range to the row's (0181), so this scales it back; a curse's rows run the other way */
int AffixRoll(const PLStruct &pl, const IblisItemAffix &a)
{
	int r = pl.PLParam1;
	for (int m = 0; m < 3; m++)
		if (a.abHas[m] && a.anMax[m] != a.anMin[m]) {
			const double f = (double)(a.anValue[m] - a.anMin[m]) / (double)(a.anMax[m] - a.anMin[m]);
			r = pl.PLParam1 + (int)(f * (pl.PLParam2 - pl.PLParam1) + (f >= 0 ? 0.5 : -0.5));
			break;
		}
	if (r < pl.PLParam1)
		r = pl.PLParam1;
	if (r > pl.PLParam2)
		r = pl.PLParam2;
	const char *n = NULL;
	switch (pl.PLPower) {   /* the curses (PowerRoll's): their rows run from the worst */
	case IPL_TOHIT_CURSE: case IPL_DAMP_CURSE: case IPL_TOHIT_DAMP_CURSE: case IPL_ACP_CURSE: case IPL_STR_CURSE:
	case IPL_MAG_CURSE: case IPL_DEX_CURSE: case IPL_VIT_CURSE: case IPL_ATTRIBS_CURSE: case IPL_GETHIT_CURSE:
	case IPL_LIFE_CURSE: case IPL_MANA_CURSE: case IPL_DUR_CURSE:
		r = pl.PLParam1 + pl.PLParam2 - r;
		break;
	}
	(void)n;
	return r;
}

/* GetItemPower's SaveItemPower for an affix with the drawn number r (not a random one), and its value (PLVal) */
void ApplyAffix(ItemStruct &it, const PLStruct &pl, int r, bool bPrefix)
{
	const bool bSecond = it._iVAdd1 || it._iVMult1;   /* SaveItemPower's slot */
	dki_item[0] = it;
	int nPower = pl.PLPower;
	if (nPower == IPL_TOHIT_DAMP || nPower == IPL_TOHIT_DAMP_CURSE
#ifdef HELLFIRE
	    || nPower == IPL_DOPPELGANGER
#endif
	) {
		/* the to-hit's own draw (r2) from its range for the row's param1, at the damage's place in its range */
		static const int aRange[][3] = { { 20, 1, 5 }, { 36, 6, 10 }, { 51, 11, 15 }, { 66, 16, 20 }, { 81, 21, 30 },
			{ 96, 31, 40 }, { 111, 41, 50 }, { 126, 51, 75 }, { 151, 76, 100 } };
		static const int aCurse[][3] = { { 25, 1, 5 }, { 50, 6, 10 } };
		const bool bCurse = nPower == IPL_TOHIT_DAMP_CURSE;
		int lo = 0, hi = 0;
		for (const auto &t : aRange)
			if (!bCurse && t[0] == pl.PLParam1)
				lo = t[1], hi = t[2];
		for (const auto &t : aCurse)
			if (bCurse && t[0] == pl.PLParam1)
				lo = t[1], hi = t[2];
		const int r2 = pl.PLParam2 > pl.PLParam1 ? lo + (r - pl.PLParam1) * (hi - lo) / (pl.PLParam2 - pl.PLParam1) : lo;
		dki_item[0]._iPLDam += bCurse ? -r : r;
		dki_item[0]._iPLToHit += bCurse ? -r2 : r2;
#ifdef HELLFIRE
		if (nPower == IPL_DOPPELGANGER)
			dki_item[0]._iDamAcFlags |= ISPLHF_DOPPELGANGER;
#endif
	} else if (nPower == IPL_CHARGES || nPower == IPL_SPELL) {
		/* the charges are the item's own (UserItemInfo) */
	} else {
		int dummy = 0;
		if (PowerRoll(it, pl, &dummy) || nPower == IPL_DUR || nPower == IPL_DUR_CURSE)
			SaveItemPower(0, nPower, r, r, pl.PLMinVal, pl.PLMaxVal, pl.PLMultVal);   /* RndPL(r, r) is r */
		else
			SaveItemPower(0, nPower, pl.PLParam1, pl.PLParam2, pl.PLMinVal, pl.PLMaxVal, pl.PLMultVal);
	}
	it = dki_item[0];
	if (bSecond) {
		it._iVAdd2 = PLVal(r, pl.PLParam1, pl.PLParam2, pl.PLMinVal, pl.PLMaxVal);
		it._iVMult2 = pl.PLMultVal;
	} else {
		it._iVAdd1 = PLVal(r, pl.PLParam1, pl.PLParam2, pl.PLMinVal, pl.PLMaxVal);
		it._iVMult1 = pl.PLMultVal;
	}
	char istr[128];
	if (bPrefix) {
		snprintf(istr, sizeof(istr), "%s %s", pl.PLName, it._iIName);
		it._iPrePower = pl.PLPower;
	} else {
		snprintf(istr, sizeof(istr), "%s of %s", it._iIName, pl.PLName);
		it._iSufPower = pl.PLPower;
	}
	strncpy(it._iIName, istr, sizeof(it._iIName) - 1);
	it._iIName[sizeof(it._iIName) - 1] = '\0';
	it._iMagical = ITEM_QUALITY_MAGIC;
}

/* one of the player's items as Diablo's: its base (GetItemAttrs), a book's or a staff's spell (GetBookSpell,
 * GetStaffSpell), its affixes or its unique, its durability, armour and charges; false for an item Diablo has no base
 * for */
bool MakeItem(const IblisUserItem &u, ItemStruct &it, char *szWhy, size_t nWhy)
{
	const int idx = DiabloIndexOf(u.szCode);
	if (idx < 0) {
		snprintf(szWhy, nWhy, "%s has no Diablo base", u.szCode);
		return false;
	}
	IblisUserItemInfo tInfo;
	memset(&tInfo, 0, sizeof(tInfo));
	tInfo.nSize = sizeof(tInfo);
	if (!gpEngine->UserItemInfo(u.nItemId, &tInfo)) {
		snprintf(szWhy, nWhy, "%s: the engine told nothing of it", u.szCode);
		return false;
	}
	SetRndSeed(0);
	GetItemAttrs(0, idx, tInfo.nItemLevel > 0 ? tInfo.nItemLevel : 1);
	it = dki_item[0];
	/* a book's spell (GetBookSpell): the Darkening's book suffix names it */
	strcpy(it._iName, AllItemsList[idx].iName);
	strcpy(it._iIName, AllItemsList[idx].iName);
	it._ivalue = it._iIvalue = AllItemsList[idx].iValue;
	it._iSpell = AllItemsList[idx].iSpell;
	it._iMinMag = AllItemsList[idx].iMinMag;
	const bool bBook = it._iMiscId == IMISC_BOOK;
	if (bBook) {
		const int s = SpellOfBook(tInfo.tSuffix.szName);
		if (s > 0) {
			strcat(it._iName, spelldata[s].sNameText);
			strcat(it._iIName, spelldata[s].sNameText);
			it._iSpell = s;
			it._iMinMag = spelldata[s].sMinInt;
			it._ivalue += spelldata[s].sBookCost;
			it._iIvalue += spelldata[s].sBookCost;
		}
	}
	/* a staff's spell (GetStaffSpell): its charged skill */
	const int nStaffSpell = it._iMiscId == IMISC_STAFF ? SpellOfSkill(tInfo.nChargedSkill) : -1;
	if (nStaffSpell > 0) {
		char istr[128];
		snprintf(istr, sizeof(istr), "%s of %s", it._iName, spelldata[nStaffSpell].sNameText);
		strncpy(it._iName, istr, sizeof(it._iName) - 1);
		strncpy(it._iIName, istr, sizeof(it._iIName) - 1);
		it._iSpell = nStaffSpell;
		it._iCharges = tInfo.nCharges;
		it._iMaxCharges = tInfo.nMaxCharges;
		it._iMinMag = spelldata[nStaffSpell].sMinInt;
		/* GetStaffSpell prices the charges it rolled, before GetStaffPower's Plentiful or Bountiful (SaveItemPower's
		 * IPL_CHARGES) doubles or triples them */
		int nRolled = tInfo.nMaxCharges;
		const int nPre = tInfo.szUnique[0] ? -1 : AffixIndexOf(true, tInfo.tPrefix.szName);
		if (nPre >= 0 && PL_Prefix[nPre].PLPower == IPL_CHARGES && PL_Prefix[nPre].PLParam1 > 1)
			nRolled /= PL_Prefix[nPre].PLParam1;
		const int v = nRolled * spelldata[nStaffSpell].sStaffCost / 5;
		it._ivalue += v;
		it._iIvalue += v;
	}
	if (tInfo.szUnique[0]) {   /* a unique: Diablo's of that name (UniqueItemList), its value */
		for (int k = 0; UniqueItemList[k].UIItemId != UITYPE_INVALID; k++)
			if (_stricmp(DarkeningUniqueRow(UniqueItemList[k].UIName), tInfo.szUnique) == 0) {
				it._iMagical = ITEM_QUALITY_UNIQUE;
				strncpy(it._iIName, UniqueItemList[k].UIName, sizeof(it._iIName) - 1);
				it._iIvalue = UniqueItemList[k].UIValue;
				it._iUid = k;
				break;
			}
	} else if (!bBook) {
		const PLStruct *apAffix[2] = { NULL, NULL };
		for (int a = 0; a < 2; a++) {
			const IblisItemAffix &tAffix = a == 0 ? tInfo.tPrefix : tInfo.tSuffix;
			const int j = AffixIndexOf(a == 0, tAffix.szName);
			if (j < 0)
				continue;
			apAffix[a] = &(a == 0 ? PL_Prefix : PL_Suffix)[j];
			ApplyAffix(it, *apAffix[a], AffixRoll(*apAffix[a], tAffix), a == 0);
		}
		if ((apAffix[0] || apAffix[1]) && !control_WriteStringToBuffer((BYTE *)it._iIName)) {
			/* GetItemPower, GetStaffPower: a name too wide for the box is made from the base's short name */
			char istr[128];
			snprintf(istr, sizeof(istr), "%s", AllItemsList[idx].iSName ? AllItemsList[idx].iSName : AllItemsList[idx].iName);
			char tmp[128];
			if (apAffix[0]) {
				snprintf(tmp, sizeof(tmp), "%s %s", apAffix[0]->PLName, istr);
				strcpy(istr, tmp);
			}
			if (nStaffSpell > 0) {
				snprintf(tmp, sizeof(tmp), "%s of %s", istr, spelldata[nStaffSpell].sNameText);
				strcpy(istr, tmp);
			}
			if (apAffix[1]) {
				snprintf(tmp, sizeof(tmp), "%s of %s", istr, apAffix[1]->PLName);
				strcpy(istr, tmp);
			}
			strncpy(it._iIName, istr, sizeof(it._iIName) - 1);
		}
		if (it._iMagical == ITEM_QUALITY_MAGIC) {   /* CalcItemValue */
			int v = it._iVMult1 + it._iVMult2;
			if (v > 0)
				v *= it._ivalue;
			if (v < 0)
				v = it._ivalue / v;
			v = it._iVAdd1 + it._iVAdd2 + v;
			it._iIvalue = v <= 0 ? 1 : v;
		}
	}
	if (tInfo.nMaxDurability > 0) {
		it._iDurability = tInfo.nDurability;
		it._iMaxDur = tInfo.nMaxDurability;
	}
	if (tInfo.nDefense > 0)
		it._iAC = tInfo.nDefense;
	it._iIdentified = u.bIdentified || u.nQuality <= IBLIS_QUALITY_NORMAL;
	it._iStatFlag = StoreStatOk(&it);
	return true;
}

/* SmithSellOk, WitchSellOk */
bool SellOk(const ItemStruct &it, bool bWitch)
{
	if (it._itype == ITYPE_NONE || it._itype == ITYPE_GOLD || it.IDidx == IDI_LAZSTAFF)
		return false;
	if (bWitch) {
		bool rv = it._itype == ITYPE_MISC;
#ifdef HELLFIRE
		if (it._iMiscId > 29 && it._iMiscId < 41)
			rv = false;
		if (it._iClass == ICLASS_QUEST)
			rv = false;
		if (it._itype == ITYPE_STAFF && it._iSpell != SPL_NULL)
#else
		if (it._itype == ITYPE_STAFF)
#endif
			rv = true;
		if (it.IDidx >= IDI_FIRSTQUEST && it.IDidx <= IDI_LASTQUEST)
			rv = false;
		return rv;
	}
#ifdef HELLFIRE
	if (it._iMiscId > IMISC_OILFIRST && it._iMiscId < IMISC_OILLAST)
		return true;
	if (it._itype == ITYPE_MISC || it._itype == ITYPE_FOOD || it._iClass == ICLASS_QUEST)
		return false;
	if (it._itype == ITYPE_STAFF && it._iSpell != SPL_NULL)
		return false;
#else
	if (it._itype == ITYPE_MISC || it._itype == ITYPE_FOOD || it._itype == ITYPE_STAFF)
		return false;
#endif
	return true;
}

/* S_StartSRepair, S_StartWRecharge, S_StartSIdentify: what he wears (Diablo's InvBody places, as Diablo II's body
 * locations: the head 1, the chest 3, the left hand (the weapon's) 4, the right 5, the rings 7 and 6, the amulet 2),
 * then his inventory, each priced as AddStoreHoldRepair, AddStoreHoldRecharge and AddStoreHoldId price it */
void AddHold(PlayerStores &s, const ItemStruct &tItem, unsigned int nId)
{
	ItemStruct it = tItem;
	if (s.nList == STORE_SREPAIR) {   /* AddStoreHoldRepair */
		if (it._iMagical != ITEM_QUALITY_NORMAL && it._iIdentified)
			it._ivalue = 30 * it._iIvalue / 100;
		int v = it._iMaxDur > 0 ? it._ivalue * (100 * (it._iMaxDur - it._iDurability) / it._iMaxDur) / 100 : 0;
		if (!v) {
			if (it._iMagical != ITEM_QUALITY_NORMAL && it._iIdentified)
				return;
			v = 1;
		}
		if (v > 1)
			v >>= 1;
		it._iIvalue = it._ivalue = v;
	} else if (s.nList == STORE_WRECHARGE) {   /* AddStoreHoldRecharge */
		it._ivalue += spelldata[it._iSpell].sStaffCost;
		it._ivalue = it._iMaxCharges > 0 ? it._ivalue * (100 * (it._iMaxCharges - it._iCharges) / it._iMaxCharges) / 100 >> 1 : 0;
		it._iIvalue = it._ivalue;
	} else {   /* AddStoreHoldId */
		it._ivalue = it._iIvalue = 100;
	}
	if (s.nSell >= 48)
		return;
	s.aSell[s.nSell] = it;
	s.aSellId[s.nSell] = nId;
	s.nSell++;
}

bool ServiceOk(const PlayerStores &s, const ItemStruct &it, bool bWorn)
{
	if (it._itype == ITYPE_NONE)
		return false;
	if (s.nList == STORE_SREPAIR) {   /* the body's: _iDurability != _iMaxDur; SmithRepairOk */
		if (!bWorn && (it._itype == ITYPE_MISC || it._itype == ITYPE_GOLD || it._itype == ITYPE_FOOD))
			return false;
		return it._iDurability != it._iMaxDur;
	}
	if (s.nList == STORE_WRECHARGE) {   /* the weapon hand's; WitchRechargeOk */
		bool rv = it._itype == ITYPE_STAFF && it._iCharges != it._iMaxCharges;
#ifdef HELLFIRE
		if ((it._iMiscId == IMISC_UNIQUE || it._iMiscId == IMISC_STAFF) && it._iCharges < it._iMaxCharges)
			rv = true;
#endif
		return rv && it._iMaxCharges > 0;
	}
	return it._iMagical != ITEM_QUALITY_NORMAL && !it._iIdentified;   /* IdItemOk */
}

void MakeServiceList(PlayerStores &s, const IblisQuestEvent *pEvent, const IblisUserItem *aItems, int nItems)
{
	static const int aRepair[] = { 1, 3, 4, 5 }, aRecharge[] = { 4 }, aIdentify[] = { 1, 3, 4, 5, 7, 6, 2 };
	const int *pBody = s.nList == STORE_SREPAIR ? aRepair : s.nList == STORE_WRECHARGE ? aRecharge : aIdentify;
	const int nBody = s.nList == STORE_SREPAIR ? 4 : s.nList == STORE_WRECHARGE ? 1 : 7;
	char szWhy[96];
	for (int b = 0; b < nBody; b++)
		for (int i = 0; i < nItems; i++)
			if (aItems[i].nPlace == 0 && aItems[i].nBodyLocation == pBody[b]) {
				ItemStruct it;
				if (MakeItem(aItems[i], it, szWhy, sizeof(szWhy)) && ServiceOk(s, it, true))
					AddHold(s, it, aItems[i].nItemId);
			}
	for (int i = 0; i < nItems; i++)
		if (aItems[i].nPlace == 1) {
			ItemStruct it;
			if (MakeItem(aItems[i], it, szWhy, sizeof(szWhy)) && ServiceOk(s, it, false))
				AddHold(s, it, aItems[i].nItemId);
		}
	s.aSell[s.nSell]._itype = ITYPE_NONE;
	(void)pEvent;
}

/* SmithRepairItem, WitchRechargeItem, StoryIdItem: the gold taken, the item made whole, full or known; true for an
 * identified item (S_StartIdShow follows) */
bool ServeItem(PlayerStores &s, const IblisQuestEvent *pEvent)
{
	if (s.nHoldIdx < 0 || s.nHoldIdx >= s.nSell)
		return false;
	const ItemStruct &it = s.aSell[s.nHoldIdx];
	const unsigned int nId = s.aSellId[s.nHoldIdx];
	const int nPrice = it._iIvalue;
	bool bDone = false;
	if (s.nList == STORE_SREPAIR)
		bDone = gpEngine->UserTargetItem(nId) && gpEngine->SkillSetItemStat(72, 0, it._iMaxDur);   /* durability */
	else if (s.nList == STORE_WRECHARGE)
		bDone = gpEngine->UserRechargeItem && gpEngine->UserRechargeItem(nId);
	else
		bDone = gpEngine->UserIdentifyItem(nId) != 0;
	char szLine[192];
	snprintf(szLine, sizeof(szLine), "stores: %s %s %s for %d gold%s", pEvent->szPlayerName,
	    s.nList == STORE_SREPAIR ? "repaired" : s.nList == STORE_WRECHARGE ? "recharged" : "identified", ListName(s, it, true),
	    nPrice, bDone ? "" : " (not done)");
	gpEngine->Log(szLine);
	if (bDone)
		gpEngine->UserAddStat(14, -nPrice);   /* TakePlrsMoney */
	return bDone && s.nList == STORE_SIDENTIFY;
}

/* S_StartIdShow: the item known now, its name and lines, "Done" */
void ShowIdentified(PlayerStores &s, const IblisQuestEvent *pEvent, unsigned int nId)
{
	ShowTitle(s);
	IblisUserItem aItems[128];
	int nItems = gpEngine->UserItems(aItems, 128);
	if (nItems > 128)
		nItems = 128;
	char szWhy[96];
	for (int i = 0; i < nItems; i++) {
		ItemStruct it;
		if (aItems[i].nItemId != nId || !MakeItem(aItems[i], it, szWhy, sizeof(szWhy)))
			continue;
		it._iIdentified = TRUE;
		int nColour = 0;
		if (it._iMagical != ITEM_QUALITY_NORMAL)
			nColour = IBLIS_MENU_BLUE;
		if (!it._iStatFlag)
			nColour = IBLIS_MENU_RED;
		gpEngine->QuestMenuLine(7, "darkening:ui:stores.S_StartIdShow.0", 0, IBLIS_MENU_CENTRED, -1);
		gpEngine->QuestMenuText(11, it._iIName, 20, nColour, -1);
		PrintStoreItem(&it, 12, nColour);
		break;
	}
	gpEngine->QuestMenuLine(18, "darkening:ui:stores.S_StartIdShow.1", 0, IBLIS_MENU_CENTRED | IBLIS_MENU_CHOOSABLE, -1);
	gpEngine->QuestMenuShow(MENU_IDSHOW, 1, 18);
	(void)pEvent;
}

/* S_StartSSell, S_StartWSell: the inventory's items (InvList), then the belt's (SpdList; Griswold's in Hellfire), each
 * at a quarter of its value (its magic value when known), at least 1 */
void MakeSellList(PlayerStores &s, const IblisQuestEvent *pEvent, bool bWitch)
{
	s.nSell = 0;
	IblisUserItem aItems[128];
	int nItems = gpEngine->UserItems(aItems, 128);
	if (nItems > 128)
		nItems = 128;
	char szWhy[96], szLine[192];
	if (s.nList == STORE_SREPAIR || s.nList == STORE_WRECHARGE || s.nList == STORE_SIDENTIFY) {
		MakeServiceList(s, pEvent, aItems, nItems);
		return;
	}
	for (int nPlace = 1; nPlace <= 2; nPlace++) {
#ifndef HELLFIRE
		if (nPlace == 2 && !bWitch)
			continue;
#endif
		for (int i = 0; i < nItems && i < 128 && s.nSell < 48; i++) {
			if (aItems[i].nPlace != nPlace)
				continue;
			ItemStruct it;
			if (!MakeItem(aItems[i], it, szWhy, sizeof(szWhy))) {
				snprintf(szLine, sizeof(szLine), "stores: %s's item %u not for sale: %s", pEvent->szPlayerName, aItems[i].nItemId, szWhy);
				gpEngine->Log(szLine);
				continue;
			}
			if (!SellOk(it, bWitch))
				continue;
			if (it._iMagical != ITEM_QUALITY_NORMAL && it._iIdentified)
				it._ivalue = it._iIvalue;
			if ((it._ivalue >>= 2) == 0)
				it._ivalue = 1;
			it._iIvalue = it._ivalue;
			s.aSell[s.nSell] = it;
			s.aSellId[s.nSell] = aItems[i].nItemId;
			s.nSell++;
		}
	}
	s.aSell[s.nSell]._itype = ITYPE_NONE;
}

/* StoreSellItem: the item taken away, its price added to his gold, the list made again from its start */
void SellItem(PlayerStores &s, const IblisQuestEvent *pEvent)
{
	if (s.nHoldIdx < 0 || s.nHoldIdx >= s.nSell)
		return;
	const ItemStruct &it = s.aSell[s.nHoldIdx];
	const int nPrice = it._iIvalue;
	char szLine[192];
	if (!gpEngine->UserTargetItem(s.aSellId[s.nHoldIdx]) || !gpEngine->SkillDestroyItem()) {
		snprintf(szLine, sizeof(szLine), "stores: %s's %s could not be taken", pEvent->szPlayerName, it._iName);
		gpEngine->Log(szLine);
	} else {
		const int nGot = gpEngine->UserGold(nPrice);
		snprintf(szLine, sizeof(szLine), "stores: %s sold %s for %d gold (%d added)", pEvent->szPlayerName,
		    it._iMagical != ITEM_QUALITY_NORMAL && it._iIdentified ? it._iIName : it._iName, nPrice, nGot);
		gpEngine->Log(szLine);
	}
	MakeSellList(s, pEvent, s.nList == STORE_WSELL);
	s.nPos = 0;
}

} // namespace

/* stores.cpp SetupTownStores, each time the player comes into town: Griswold's, Adria's, Pepin's and Wirt's items made
 * again, the premium items kept and the empty places filled, from the deepest dungeon level he has been in
 * (_pLvlVisited, single player's rule) */
/* Diablo II's trade window in place of the store box's lists */
extern "C" bool StoresTradeOn()
{
	return Strength().bOn && gpEngine->nSize >= (int)(offsetof(IblisEngine, TradeOpen) + sizeof(void *)) && gpEngine->TradeOpen;
}

/* one more thing in a player's stock (idx Diablo's base, or the nClass-th kind of class item); its place, or -1 */
static int StockAdd(PlayerStock &t, const IblisQuestEvent *pEvent, int nTowner, int idx, int nClass, int nQuality, bool bPremium, bool bAlways)
{
	/* a shop's item level, as Diablo II's shops: a little over the monsters' where he has been, or at Wirt's his own */
	int nLevel = StrengthArea(t.nDlvl > 6 ? t.nDlvl - 2 : 1, pEvent->nDifficulty) + 4;
	if (nTowner == 8)
		nLevel = pEvent->nPlayerLevel - 5 + random_(50, 10);
	nLevel = nLevel < 5 ? 5 : nLevel > 99 ? 99 : nLevel;
	if (nTowner == 8 && nClass < 0) {
		idx = DarkeningGambleBase(nLevel, idx);
		if (idx < 0)
			return -1;
	}
	IblisMonsterDrop tDrop;
	if (!DarkeningStockItem(&tDrop, idx, nClass, nLevel, t.nDlvl, pEvent->nDifficulty, nQuality))
		return -1;
	StockItem i;
	i.nTowner = nTowner;
	i.bPremium = bPremium;
	i.bAlways = bAlways;
	i.bGone = false;
	i.nLevel = tDrop.nItemLevel;
	i.nQuality = tDrop.nQuality;
	i.sItem = tDrop.szItem;
	i.sPrefix = tDrop.szPrefix ? tDrop.szPrefix : "";
	i.sSuffix = tDrop.szSuffix ? tDrop.szSuffix : "";
	i.sUnique = tDrop.szUnique ? tDrop.szUnique : "";
	i.sSkill = tDrop.szChargedSkill ? tDrop.szChargedSkill : "";
	i.nChargedLevel = tDrop.nChargedLevel;
	i.nCharges = tDrop.nCharges;
	i.nSeed = (unsigned int)GetRndSeed() * 0x9E3779B1u + (unsigned int)t.aItems.size();
	t.aItems.push_back(i);
	return (int)t.aItems.size() - 1;
}

/* the stock put to the engine: the item, its tag its place in the list */
static int StockGive(const StockItem &i, int nTag)
{
	IblisMonsterDrop d;
	memset(&d, 0, sizeof(d));
	d.nSize = sizeof(d);
	d.szItem = i.sItem.c_str();
	d.nItemLevel = i.nLevel;
	d.nQuality = i.nQuality;
	d.szPrefix = i.sPrefix.empty() ? NULL : i.sPrefix.c_str();
	d.szSuffix = i.sSuffix.empty() ? NULL : i.sSuffix.c_str();
	d.szUnique = i.sUnique.empty() ? NULL : i.sUnique.c_str();
	d.szChargedSkill = i.sSkill.empty() ? NULL : i.sSkill.c_str();
	d.nChargedLevel = i.nChargedLevel;
	d.nCharges = i.nCharges;
	return gpEngine->TradeAdd(&d, i.nSeed, nTag, (i.bAlways ? IBLIS_TRADE_ALWAYS : 0) | (i.nTowner == 8 ? IBLIS_TRADE_GAMBLE : 0));
}

/* Wirt's fourteen, as Diablo II gambles: a ring, an amulet, weapons and armour, and the class items; mostly magic, one in
 * ten rare, one in two thousand unique (Diablo II's odds). New each time he is asked. */
static void StockGamble(PlayerStock &t, const IblisQuestEvent *pEvent)
{
	for (size_t i = 0; i < t.aItems.size(); i++)
		if (t.aItems[i].nTowner == 8)
			t.aItems.erase(t.aItems.begin() + i--);
	const int nKinds = (int)Strength().aClass.size();
	for (int n = 0; n < 14; n++) {
		const int nRoll = random_(50, 2000);
		const int nQuality = nRoll < 1 ? IBLIS_QUALITY_UNIQUE : nRoll < 201 ? IBLIS_QUALITY_RARE : IBLIS_QUALITY_MAGIC;
		const int nClass = n >= 2 && n < 2 + nKinds ? n - 2 : -1;
		StockAdd(t, pEvent, 8, n == 0 ? ITYPE_RING : n == 1 ? ITYPE_AMULET : -1, nClass, nClass >= 0 && nRoll < 1 ? IBLIS_QUALITY_RARE : nQuality,
		    false, false);
	}
}

/* what StoresSetupTown made, on Diablo II's strength; Griswold also has one of each kind of class item, plain, and one with
 * powers */
static void StockMake(PlayerStores &s, const IblisQuestEvent *pEvent, int nDlvl)
{
	PlayerStock &t = Stocks()[pEvent->nPlayerId];
	t.aItems.clear();
	t.nDlvl = nDlvl;
	t.bMade = true;
	const int nKinds = (int)Strength().aClass.size();
	for (int i = 0; i < SMITH_PREMIUM_ITEMS; i++)
		if (s.aPremium[i]._itype != ITYPE_NONE)
			StockAdd(t, pEvent, 1, s.aPremium[i].IDidx, -1, IBLIS_QUALITY_MAGIC, true, false);
	for (int k = 0; k < nKinds; k++) {
		StockAdd(t, pEvent, 1, 0, k, IBLIS_QUALITY_MAGIC, true, false);
		StockAdd(t, pEvent, 1, 0, k, IBLIS_QUALITY_NORMAL, false, false);
	}
	for (int i = 0; i < SMITH_ITEMS && s.aSmith[i]._itype != ITYPE_NONE; i++)
		StockAdd(t, pEvent, 1, s.aSmith[i].IDidx, -1, IBLIS_QUALITY_NORMAL, false, false);
	for (int i = 0; i < WITCH_ITEMS && s.aWitch[i]._itype != ITYPE_NONE; i++)
		StockAdd(t, pEvent, 6, s.aWitch[i].IDidx, -1, IBLIS_QUALITY_NORMAL, false, i < 3);
	if (DarkeningAdriaBrews(pEvent->nPlayerId, pEvent->nDifficulty)) {   /* her own potion, once her errand for it is done; it never runs out */
		StockItem i = {};
		i.nTowner = 6;
		i.bAlways = true;
		i.nLevel = 15;
		i.nQuality = IBLIS_QUALITY_NORMAL;
		i.sItem = "dap";
		i.nSeed = (unsigned int)GetRndSeed();
		t.aItems.push_back(i);
	}
	for (int i = 0; i < 20 && s.aHeal[i]._itype != ITYPE_NONE; i++)
		StockAdd(t, pEvent, 2, s.aHeal[i].IDidx, -1, IBLIS_QUALITY_NORMAL, false, i < 2);
}

extern "C" void StoresSetupTown(const IblisQuestEvent *pEvent, int nDeepest);
/* a townsperson's trade window (nTowner his talk_id, nNpcId his unit): false when it didn't open */
extern "C" bool StoresTrade(const IblisQuestEvent *pEvent, int nTowner, unsigned int nNpcId)
{
	if (!Stocks()[pEvent->nPlayerId].bMade)
		StoresSetupTown(pEvent, 0);
	PlayerStock &t = Stocks()[pEvent->nPlayerId];
	if (nTowner == 8)
		StockGamble(t, pEvent);
	if (!gpEngine->TradeBegin(nNpcId))
		return false;
	int nMade = 0, nLeft = 0;
	for (size_t i = 0; i < t.aItems.size(); i++)
		if (t.aItems[i].nTowner == nTowner && !t.aItems[i].bGone)
			(StockGive(t.aItems[i], (int)i) ? nMade : nLeft)++;
	const int bOpen = gpEngine->TradeOpen(nTowner == 8 ? IBLIS_TRADE_GAMBLE : nTowner == 1 ? IBLIS_TRADE_REPAIR : 0);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "stores: %s trades (%d): %d items, %d with no room or not made%s", pEvent->szPlayerName, nTowner, nMade,
	    nLeft, bOpen ? "" : "; the window didn't open");
	gpEngine->Log(szLine);
	return bOpen != 0;
}

/* he bought one: Griswold puts another premium item in its place (SpawnPremium), Wirt another to gamble on */
extern "C" void StoresSold(const IblisQuestEvent *pEvent)
{
	PlayerStock &t = Stocks()[pEvent->nPlayerId];
	const int n = pEvent->nExit;
	if (n < 0 || n >= (int)t.aItems.size() || t.aItems[n].bGone)
		return;
	const StockItem i = t.aItems[n];
	char szLine[320];
	snprintf(szLine, sizeof(szLine), "stores: %s bought %s (level %d, quality %d; %s; %s) from %d", pEvent->szPlayerName, i.sItem.c_str(), i.nLevel,
	    i.nQuality, i.sPrefix.c_str(), i.sSuffix.c_str(), i.nTowner);
	gpEngine->Log(szLine);
	if (i.bAlways)
		return;
	t.aItems[n].bGone = true;
	int nNew = -1;
	if (i.bPremium) {
		PlayerStores &s = StoresOf(pEvent->nPlayerId);
		int nPlaces[SMITH_PREMIUM_ITEMS], nCount = 0;
		for (int k = 0; k < SMITH_PREMIUM_ITEMS; k++)
			if (s.aPremium[k]._itype != ITYPE_NONE)
				nPlaces[nCount++] = k;
		if (nCount)
			nNew = StockAdd(t, pEvent, 1, s.aPremium[nPlaces[random_(50, nCount)]].IDidx, -1, IBLIS_QUALITY_MAGIC, true, false);
	}
	if (nNew >= 0)
		StockGive(t.aItems[nNew], nNew);
}

extern "C" void StoresSetupTown(const IblisQuestEvent *pEvent, int nDeepest)
{
	PlayerStores &s = StoresOf(pEvent->nPlayerId);
	SetPlayer(pEvent);
	SetRndSeed((int)((glSeedTbl[0] | 1) * GetTickCount()));   /* | 1: a game begun in town has no seeds yet, and had one stock always */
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
	if (StoresTradeOn())
		StockMake(s, pEvent, l);
	int nSmith = 0;
	while (nSmith < SMITH_ITEMS && s.aSmith[nSmith]._itype != ITYPE_NONE)
		nSmith++;
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "stores: %s came into town (deepest level %d, store level %d): Griswold has %d items, the first %s for %d",
	    pEvent->szPlayerName, nDeepest, l, nSmith, nSmith ? s.aSmith[0]._iName : "-", nSmith ? s.aSmith[0]._iIvalue : 0);
	gpEngine->Log(szLine);
}

/* whether Wirt has an item for this player (boyitem), for S_StartBoy's two menus */
extern "C" bool StoresBoyHasItem(const IblisQuestEvent *pEvent)
{
	PlayerStores &s = StoresOf(pEvent->nPlayerId);
	if (!s.bMade)
		StoresSetupTown(pEvent, 0);
	return s.tBoy._itype != ITYPE_NONE;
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
	else if ((nTownMenu == 1 || nTownMenu == 6) && nRow == 16 && HasSell())   /* S_SmithEnter's, S_WitchEnter's "Sell items" */
		nList = nTownMenu == 1 ? STORE_SSELL : STORE_WSELL;
	else if (nTownMenu == 1 && nRow == 18 && HasSell())   /* S_SmithEnter: "Repair items" */
		nList = STORE_SREPAIR;
	else if (nTownMenu == 6 && nRow == 18 && HasSell() && HasRecharge())   /* S_WitchEnter: "Recharge staves" */
		nList = STORE_WRECHARGE;
	else if (nTownMenu == 4 && nRow == 14 && HasSell())   /* S_StoryEnter: "Identify an item" */
		nList = STORE_SIDENTIFY;
	else if (nTownMenu == 2 && nRow == 14)   /* S_HealerEnter (Hellfire's): "Buy items" */
		nList = STORE_HBUY;
	else if (nTownMenu == 8 && nRow == 18) {   /* S_BoyEnter: "What have you got?", 50 gold to look */
		if (!s.bMade)
			StoresSetupTown(pEvent, 0);
		if (s.tBoy._itype == ITYPE_NONE)
			return false;
		SetPlayer(pEvent);
		if (PlayerGold() < 50) {
			s.nList = STORE_BOY;
			ShowBoyNoMoney();
			return true;
		}
		gpEngine->UserAddStat(14, -50);   /* TakePlrsMoney(50) */
		ShowBBoy(s);
		return true;
	}
	if (nList >= 0) {
		if (!s.bMade)
			StoresSetupTown(pEvent, 0);
		SetPlayer(pEvent);
		s.nList = nList;
		s.nPos = 0;
		if (IsHold(s)) {   /* S_StartSSell, S_StartSRepair ...: shown even when he has nothing for it */
			MakeSellList(s, pEvent, nList == STORE_WSELL);
			ShowList(s, -1);
			return true;
		}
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
		if (IsSell(s)) {   /* S_SSellEnter, S_WSellEnter: StoreGoldFit (here Diablo II's gold limit) */
			if (gpEngine->UserGoldRoom() < pItem->_iIvalue)
				ShowNo(s, MENU_NOROOM);
			else
				ShowConfirm(s);
		} else if (PlayerGold() < pItem->_iIvalue)   /* S_SBuyEnter ... S_SRepairEnter, S_WRechargeEnter, S_SIDEnter */
			ShowNo(s, MENU_NOMONEY);
		else
			ShowConfirm(s);
		return true;
	}
	if (nMenu == MENU_CONFIRM) {   /* S_ConfirmEnter, STextESC */
		if (nRow == 18 && IsSell(s)) {   /* StoreSellItem, then StartStore(stextshold) */
			SellItem(s, pEvent);
			ShowList(s, -1);
			return true;
		}
		if (nRow == 18 && IsHold(s)) {   /* SmithRepairItem, WitchRechargeItem, StoryIdItem; then StartStore(stextshold) */
			const unsigned int nId = s.nHoldIdx >= 0 && s.nHoldIdx < s.nSell ? s.aSellId[s.nHoldIdx] : 0;
			if (ServeItem(s, pEvent)) {
				ShowIdentified(s, pEvent, nId);   /* StartStore(STORE_IDSHOW) */
				return true;
			}
			MakeSellList(s, pEvent, false);
			s.nPos = 0;
			ShowList(s, -1);
			return true;
		}
		if (nRow == 18 && s.nList == STORE_BBOY) {   /* BoyBuyItem; then Wirt's menu (stextshold = STORE_BOY) */
			if (!BuyItem(s, pEvent))
				BackToList(s);
			else if (s.tBoy._itype == ITYPE_NONE)
				pfnBack(-1);
			return true;   /* else "no room", shown by BuyItem */
		}
		if (nRow == 18 && BuyItem(s, pEvent))
			return true;
		BackToList(s);
		return true;
	}
	if (nMenu == MENU_BBOY) {   /* S_BBuyEnter, STextESC */
		if (nRow != 10) {   /* "Leave", Esc: the store closes (stextflag = STORE_NONE) */
			gpEngine->QuestMenuClose();
			return true;
		}
		s.nHoldRow = 10;
		s.nHoldIdx = 0;
		if (PlayerGold() < s.tHold._iIvalue)
			ShowNo(s, MENU_NOMONEY);
		else
			ShowConfirm(s);
		return true;
	}
	if (nMenu == MENU_IDSHOW) {   /* "Done", STextESC: the identify list again (StartStore(STORE_SIDENTIFY)) */
		MakeSellList(s, pEvent, false);
		s.nPos = 0;
		ShowList(s, -1);
		return true;
	}
	if (nMenu == MENU_NOMONEY && s.nList == STORE_BOY) {   /* back to Wirt's menu, "What have you got?" chosen */
		pfnBack(18);
		return true;
	}
	if (nMenu == MENU_NOMONEY || nMenu == MENU_NOROOM) {   /* S_NoMoneyEnter, S_NoRoomEnter, STextESC */
		BackToList(s);
		return true;
	}
	return false;
}
