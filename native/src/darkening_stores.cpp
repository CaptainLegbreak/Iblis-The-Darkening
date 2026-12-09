/* Diablo's stores (Devilution stores.cpp), on Iblis-Engine's store box (0154, its lists 0180) and its QuestGiveItem
 * (0181): what each townsperson has for sale is made by Devilution's own items.cpp (SpawnSmith ... SpawnPremium, from
 * SetupTownStores each time the player comes into town), kept per player, shown as stores.cpp shows it, and bought as
 * stores.cpp sells it (the gold taken, the item put in his inventory). So far Griswold's basic items; the rest of the
 * stores follow (docs/HANDOFF.md, "Townsfolk").
 *
 * Differences from Diablo: the player's strength, magic and dexterity that make an item red are his base ones (Diablo's
 * count his items); whether the item fits his inventory is known when it is put there, so "no room" shows after "Yes"
 * rather than before the question; the item goes where Diablo II puts a bought item, not where StoreAutoPlace would. */
#include "all.h"
#include "IblisModApi.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>

extern const IblisEngine *gpEngine;
extern "C" const char *DarkeningItemCode(int nIndex);   // darkening_native.cpp: Diablo's item index as the base's code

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

ItemStruct *ListItems(PlayerStores &s, int nList, int *pnCount)
{
	ItemStruct *p = NULL;
	int nMax = 0;
	if (nList == STORE_SBUY) {
		p = s.aSmith;
		nMax = SMITH_ITEMS;
	}
	int n = 0;
	while (p && n < nMax && p[n]._itype != ITYPE_NONE)
		n++;
	*pnCount = n;
	return p;
}

/* S_StartSBuy and S_ScrollSBuy: the title with the player's gold, the lines, four items from stextsval, "Back" */
void ShowList(PlayerStores &s, int nSelected)
{
	int nCount = 0;
	ItemStruct *pItems = ListItems(s, s.nList, &nCount);
	char sz[128];
	sprintf(sz, "I have these items for sale :           Your gold : %i", PlayerGold());
	gpEngine->QuestMenuText(1, sz, 0, IBLIS_MENU_CENTRED | IBLIS_MENU_GOLD, -1);
	gpEngine->QuestMenuLine(3, 0, 0, IBLIS_MENU_LINE, -1);
	gpEngine->QuestMenuLine(21, 0, 0, IBLIS_MENU_LINE, -1);
	int ls = s.nPos, nDown = 5;
	for (int l = 5; l < 20; l += 4) {
		if (ls < nCount) {
			const ItemStruct &it = pItems[ls];
			const int nColour = ItemColour(it);
			gpEngine->QuestMenuText(l, it._iMagical ? it._iIName : it._iName, 20, IBLIS_MENU_CHOOSABLE | nColour, it._iIvalue);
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
	int nCount = 0;
	ItemStruct *pItems = ListItems(s, s.nList, &nCount);
	if (s.nHoldIdx < 0 || s.nHoldIdx >= nCount)
		return;
	const ItemStruct &it = pItems[s.nHoldIdx];
	char sz[128];
	sprintf(sz, "I have these items for sale :           Your gold : %i", PlayerGold());
	gpEngine->QuestMenuText(1, sz, 0, IBLIS_MENU_CENTRED | IBLIS_MENU_GOLD, -1);
	gpEngine->QuestMenuLine(3, 0, 0, IBLIS_MENU_LINE, -1);
	gpEngine->QuestMenuLine(21, 0, 0, IBLIS_MENU_LINE, -1);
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
	char sz[128];
	sprintf(sz, "I have these items for sale :           Your gold : %i", PlayerGold());
	gpEngine->QuestMenuText(1, sz, 0, IBLIS_MENU_CENTRED | IBLIS_MENU_GOLD, -1);
	gpEngine->QuestMenuLine(3, 0, 0, IBLIS_MENU_LINE, -1);
	gpEngine->QuestMenuLine(21, 0, 0, IBLIS_MENU_LINE, -1);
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

/* SmithBuyItem: the gold taken, the item put in his inventory, the list closed up */
bool BuyItem(PlayerStores &s, const IblisQuestEvent *pEvent)
{
	int nCount = 0;
	ItemStruct *pItems = ListItems(s, s.nList, &nCount);
	if (s.nHoldIdx < 0 || s.nHoldIdx >= nCount)
		return false;
	ItemStruct &it = pItems[s.nHoldIdx];
	IblisGiveItem tItem;
	memset(&tItem, 0, sizeof(tItem));
	tItem.nSize = sizeof(tItem);
	tItem.szItem = DarkeningItemCode(it.IDidx);
	tItem.nItemLevel = it._iCreateInfo & CF_LEVEL;
	tItem.nQuality = it._iMagical == ITEM_QUALITY_MAGIC ? IBLIS_QUALITY_MAGIC : IBLIS_QUALITY_NORMAL;
	tItem.bIdentified = TRUE;   /* a store's items are known (SpawnSmith's _iIdentified) */
	char szLine[192];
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
	snprintf(szLine, sizeof(szLine), "stores: %s bought %s (%s, level %d) for %d gold", pEvent->szPlayerName,
	    it._iMagical ? it._iIName : it._iName, tItem.szItem, tItem.nItemLevel, nPrice);
	gpEngine->Log(szLine);
	for (int i = s.nHoldIdx; i + 1 < nCount; i++)
		pItems[i] = pItems[i + 1];
	pItems[nCount - 1]._itype = ITYPE_NONE;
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

/* a choice in Griswold's menu, or in one of the stores' own menus: true when the stores took it. nStoreRow is the
 * townsperson's menu's row (S_SmithEnter's 12 "Buy basic items") */
extern "C" bool StoresMenu(const IblisQuestEvent *pEvent, bool bSmith, int nMenu, int nRow, void (*pfnBack)(int nSelected))
{
	if (!HasLists())
		return false;
	PlayerStores &s = StoresOf(pEvent->nPlayerId);
	if (bSmith && nRow == 12) {   /* S_SmithEnter: "Buy basic items" */
		if (!s.bMade)
			StoresSetupTown(pEvent, 0);
		SetPlayer(pEvent);
		s.nList = STORE_SBUY;
		s.nPos = 0;
		int nCount = 0;
		ListItems(s, s.nList, &nCount);
		if (nCount <= 0) {   /* StartStore: an empty list isn't shown, the smith's menu is */
			pfnBack(12);
			return true;
		}
		ShowList(s, -1);
		return true;
	}
	if (nMenu == MENU_SBUY) {
		int nCount = 0;
		ListItems(s, s.nList, &nCount);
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
		case -1:   /* S_SBuyEnter's "Back", STextESC: Griswold's menu, "Buy basic items" chosen */
			pfnBack(12);
			return true;
		}
		if (nRow < 5 || nRow > 20)
			return true;
		/* S_SBuyEnter */
		s.nHoldRow = nRow;
		s.nHoldPos = s.nPos;
		s.nHoldIdx = s.nPos + ((nRow - 5) >> 2);
		ItemStruct *pItems = ListItems(s, s.nList, &nCount);
		if (s.nHoldIdx >= nCount)
			return true;
		if (PlayerGold() < pItems[s.nHoldIdx]._iIvalue)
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
