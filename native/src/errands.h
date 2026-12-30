/* The townspeople's errands (a cut quest, The Darkening 2's; rules/darkening/cut_quests.json Q_ERRANDS: docs/CUT_QUESTS.md): favours each of six people sometimes asks,
 * picked at random from their own, one open at a time for each of them, again and again. The first talk of a visit to town may open with one (one visit in three, once
 * the player has seen dungeon level 2). While it is open the person has a topic of its name, whose box says what is wanted and what the player has of it, takes the
 * things, says the reminder again or lets the errand go. In the quest log it is named with what is wanted.
 *
 * The pack's data/darkening/errands.txt (tools/errands.py) says which errands are in, and the things they may ask for: b a base (code, level, price, name, w or a),
 * m a potion or a scroll (code, level, price, name), a an affix (p or s, its row's name, level, as shown). A thing wanted is a row's place in it; a base is wanted by
 * its family, any of the three tiers. Kept per character and difficulty in the quest state, aErrands.
 *
 * Part of darkening_quests.cpp, in its namespace. */
enum { ER_CARAVAN = 2, ER_WEAPON = 3, ER_ARMOUR = 4, ER_ENCHANT = 5, ER_LIST = 10, ER_SALE = 11 };   /* their order in cut_quests.json, from 1 */
enum { EP_SMITH = 0, EP_HEALER, EP_TAVERN, EP_WITCH, EP_BMAID, EP_PEGBOY };
const struct ErrandInfo {
	int nErrand, nWho;
	const char *szTitle;                      /* its topic and its box's title */
	const char *szStart, *szAgain, *szDone;   /* the lines */
} kErrands[] = {
	{ ER_CARAVAN, EP_SMITH, "Griswold's Caravan", "darkening:bsmith27", "darkening:bsmith28", "darkening:bsmith29" },
	{ ER_WEAPON, EP_SMITH, "Griswold's Weapon", "darkening:bsmith30", "darkening:bsmith31", "darkening:bsmith32" },
	{ ER_ARMOUR, EP_SMITH, "Griswold's Armor", "darkening:bsmith33", "darkening:bsmith34", "darkening:bsmith35" },
	{ ER_ENCHANT, EP_SMITH, "Griswold's Study", "darkening:bsmith36", "darkening:bsmith37", "darkening:bsmith38" },
	{ ER_LIST, EP_PEGBOY, "Wirt's List", "darkening:pegboy25", "darkening:pegboy26", "darkening:pegboy27" },
	{ ER_SALE, EP_PEGBOY, "Wirt's Bargain", "darkening:pegboy28", "darkening:pegboy28", 0 },
};
const char *const kErrandPeople[] = { "TOWN_SMITH", "TOWN_HEALER", "TOWN_TAVERN", "TOWN_WITCH", "TOWN_BMAID", "TOWN_PEGBOY" };
enum { MENU_ERRAND = 200, ERRAND_TOPIC = 30000, ERRAND_GIVE_ROW = 16, ERRAND_AGAIN_ROW = 18, ERRAND_FORGET_ROW = 20, ERRAND_SALE_GOLD = 1000 };

struct ErrandThing {
	char cKind;   /* b, m, a */
	char cPart;   /* w or a of a base; p or s of an affix */
	int nLevel, nCost;
	std::string sCode, sName;
};
struct ErrandTable {
	std::set<int> aIn;
	std::vector<ErrandThing> aThings;
};
const ErrandTable &Errands()
{
	static ErrandTable *pTable;
	if (pTable)
		return *pTable;
	pTable = new ErrandTable;
	unsigned int nSize = 0;
	const char *pText = (const char *)gpEngine->ReadFile("data/darkening/errands.txt", &nSize);
	const std::string sAll(pText ? pText : "", pText ? nSize : 0);
	for (size_t nAt = 0; nAt < sAll.size();) {
		size_t nEnd = sAll.find('\n', nAt);
		if (nEnd == std::string::npos)
			nEnd = sAll.size();
		std::string s = sAll.substr(nAt, nEnd - nAt);
		nAt = nEnd + 1;
		while (!s.empty() && s[s.size() - 1] == '\r')
			s.erase(s.size() - 1);
		std::vector<std::string> f(1);
		for (const char c : s)
			if (c == '\t')
				f.push_back("");
			else
				f.back() += c;
		if (f[0] == "in" && f.size() >= 2)
			pTable->aIn.insert(atoi(f[1].c_str()));
		else if ((f[0] == "b" || f[0] == "m" || f[0] == "a") && f.size() >= 6) {
			ErrandThing t;
			t.cKind = f[0][0];
			t.cPart = f[1].empty() ? 0 : f[1][0];
			t.sCode = f[2];
			t.nLevel = atoi(f[3].c_str());
			t.nCost = atoi(f[4].c_str());
			t.sName = f[5];
			pTable->aThings.push_back(t);
		}
	}
	return *pTable;
}
const ErrandInfo *ErrandOf(int nErrand)
{
	for (const ErrandInfo &e : kErrands)
		if (e.nErrand == nErrand)
			return &e;
	return 0;
}
int ErrandPerson(const char *szType)
{
	for (int i = 0; i < (int)(sizeof(kErrandPeople) / sizeof(kErrandPeople[0])); i++)
		if (!strcmp(kErrandPeople[i], szType))
			return i;
	return -1;
}
/* the errand open for a townsperson, or null */
const ErrandInfo *ErrandOpen(const QuestState &tState, const char *szType)
{
	const int nWho = Errands().aIn.empty() ? -1 : ErrandPerson(szType);
	return nWho < 0 ? 0 : ErrandOf(tState.aErrands[nWho].nErrand);
}
const ErrandThing *ErrandWants(const Errand &e, int i)
{
	const std::vector<ErrandThing> &a = Errands().aThings;
	return i < e.nCount && i < 5 && e.aPick[i] < a.size() ? &a[e.aPick[i]] : 0;
}

/* its lines in the quest log: a string of its own for a base or an affix wanted (tools/errands.py) */
void ErrandLogLine(int nWho, const Errand &e, bool bShown)
{
	const ErrandInfo *p = ErrandOf(e.nErrand);
	if (!p)
		return;
	std::string s = std::string("darkening:errand:") + std::to_string(e.nErrand);
	const ErrandThing *pWants = ErrandWants(e, 0);
	if (pWants && (e.nErrand == ER_WEAPON || e.nErrand == ER_ARMOUR || e.nErrand == ER_ENCHANT))
		s += (pWants->cKind == 'a' ? std::string(":") + pWants->cPart + ":" : std::string(":")) + pWants->sCode;
	gpEngine->QuestLogSet(s.c_str(), 50 + nWho, bShown, p->szStart, p->szStart, 5);
}
void ErrandLog(const QuestState &tState)
{
	for (int i = 0; i < 6 && !Errands().aIn.empty(); i++)
		ErrandLogLine(i, tState.aErrands[i], true);
}

/* what the player has with him: his inventory's and his belt's things, each with its row and its name as he would read it */
struct ErrandItem {
	IblisUserItem u;
	const ErrandThing *pThing;   /* its base's row, or null */
	std::string sName;
	IblisUserItemInfo tInfo;
	bool bUsed;
};
static std::string ErrandAffixName(const char *szName)
{
	std::string s = szName;
	if (s.compare(0, 10, "darkening:") == 0)
		s.erase(0, 10);
	return s.substr(0, s.find('#'));
}
std::vector<ErrandItem> ErrandItems()
{
	std::vector<ErrandItem> aOut;
	IblisUserItem aItems[128];
	int n = gpEngine->UserItems(aItems, 128);
	for (int i = 0; i < n && i < 128; i++) {
		if (aItems[i].nPlace != 1 && aItems[i].nPlace != 2)
			continue;
		ErrandItem t;
		t.u = aItems[i];
		t.pThing = 0;
		t.bUsed = false;
		memset(&t.tInfo, 0, sizeof(t.tInfo));
		t.tInfo.nSize = sizeof(t.tInfo);
		for (const ErrandThing &r : Errands().aThings)
			if (r.cKind != 'a' && !_stricmp(r.sCode.c_str(), aItems[i].szCode))
				t.pThing = &r;
		gpEngine->UserItemInfo(aItems[i].nItemId, &t.tInfo);
		if (t.pThing) {
			t.sName = t.pThing->sName;
			if (!t.u.bIdentified && t.u.nQuality >= IBLIS_QUALITY_MAGIC)
				t.sName = "Unidentified " + t.sName;
			else if (t.tInfo.szUnique[0])
				t.sName = ErrandAffixName(t.tInfo.szUnique);
			else if (t.u.nQuality == IBLIS_QUALITY_RARE)
				t.sName = "Rare " + t.sName;
			else if (t.u.nQuality == IBLIS_QUALITY_MAGIC) {
				if (t.tInfo.tPrefix.szName[0])
					t.sName = ErrandAffixName(t.tInfo.tPrefix.szName) + " " + t.sName;
				if (t.tInfo.tSuffix.szName[0])
					t.sName += " of " + ErrandAffixName(t.tInfo.tSuffix.szName);
			}
		}
		aOut.push_back(t);
	}
	return aOut;
}
/* of one family: a base's three tiers are d.., e.. and f.. of one tail; one that starts with a character has its name (Diablo's two Short Swords) */
static bool ErrandFamily(const ErrandThing &a, const ErrandThing &b)
{
	return a.cKind == 'b' && b.cKind == 'b' && (!_stricmp(a.sCode.c_str() + 1, b.sCode.c_str() + 1) || a.sName == b.sName);
}
/* the caravan's and Wirt's things: for each wanted, one the player has and no other took, a plain one before a magic one, never a rarer */
int ErrandMatch(const Errand &e, std::vector<ErrandItem> &aItems, int aFound[5])
{
	int nFound = 0;
	for (int i = 0; i < 5; i++) {
		aFound[i] = -1;
		const ErrandThing *p = ErrandWants(e, i);
		for (size_t k = 0; p && k < aItems.size(); k++) {
			const ErrandItem &t = aItems[k];
			if (t.bUsed || !t.pThing || t.u.nQuality > IBLIS_QUALITY_MAGIC)
				continue;
			if (p->cKind == 'b' ? !ErrandFamily(*p, *t.pThing) || t.u.nPlace != 1 : t.pThing->cKind != 'm' || t.pThing->sName != p->sName)
				continue;
			if (aFound[i] < 0 || t.u.nQuality < aItems[aFound[i]].u.nQuality)
				aFound[i] = (int)k;
		}
		if (aFound[i] >= 0) {
			aItems[aFound[i]].bUsed = true;
			nFound++;
		}
	}
	return nFound;
}
/* Griswold's three: the items of the player's that his work could be done on, in the order the box shows them */
std::vector<int> ErrandChoices(const Errand &e, const std::vector<ErrandItem> &aItems)
{
	std::vector<int> aOut;
	const ErrandThing *p = ErrandWants(e, 0);
	for (size_t k = 0; p && k < aItems.size() && aOut.size() < 5; k++) {
		const ErrandItem &t = aItems[k];
		if (t.u.nPlace != 1 || !t.pThing || t.pThing->cKind != 'b')
			continue;
		if (p->cKind == 'b' ? ErrandFamily(*p, *t.pThing) && tolower((unsigned char)t.pThing->sCode[0]) != 'f'
		                    : t.u.bIdentified && t.u.nQuality == IBLIS_QUALITY_MAGIC
		            && p->sCode == (p->cPart == 's' ? t.tInfo.tSuffix.szName : t.tInfo.tPrefix.szName))
			aOut.push_back((int)k);
	}
	return aOut;
}

/* where the box shows one of his choices */
static int ErrandChoiceRow(int i, int nChoices)
{
	return 10 + (nChoices <= 3 ? 2 * i : i);
}
/* rows by hand: a text of the errand's own */
static void ErrandRow(int nRow, const std::string &s, int nFlags)
{
	gpEngine->QuestMenuText(nRow, s.substr(0, 95).c_str(), 0, C | nFlags, -1);
}
void ShowErrand(Talk &t, const QuestState &tState, const char *szNote = 0)
{
	const Store &st = kStores[t.nStore];
	const ErrandInfo *p = ErrandOpen(tState, st.szType);
	if (!p) {
		ShowTalk(t, tState);
		return;
	}
	const Errand &e = tState.aErrands[p->nWho];
	std::vector<ErrandItem> aItems = ErrandItems();
	ErrandRow(2, p->szTitle, GOLD);
	gpEngine->QuestMenuLine(5, 0, 0, IBLIS_MENU_LINE, -1);
	const ErrandThing *pWants = ErrandWants(e, 0);
	if (e.nErrand == ER_CARAVAN || e.nErrand == ER_LIST) {
		int aFound[5];
		const int nFound = ErrandMatch(e, aItems, aFound);
		for (int i = 0; i < e.nCount && i < 5; i++)
			if (const ErrandThing *pThing = ErrandWants(e, i))
				ErrandRow((e.nCount <= 3 ? 8 : 6) + 2 * i, aFound[i] < 0 ? pThing->sName : aItems[aFound[i]].sName + " - you have it", aFound[i] < 0 ? 0 : BLUE);
		if (nFound == e.nCount)
			ErrandRow(ERRAND_GIVE_ROW, "Hand them over", S);
	} else if (e.nErrand == ER_SALE) {
		ErrandRow(8, "Something very special", 0);
		ErrandRow(10, szNote ? szNote : "No questions, no returns", szNote ? IBLIS_MENU_RED : 0);
		ErrandRow(ERRAND_GIVE_ROW, "Buy it for 1000 gold", S);
	} else if (pWants) {
		const std::vector<int> aChoices = ErrandChoices(e, aItems);
		ErrandRow(6, e.nErrand == ER_ENCHANT ? "A magic item with the enchantment" : "To improve, plain or magic:", 0);
		ErrandRow(8, (pWants->cPart == 's' && pWants->cKind == 'a' ? "of " : "") + pWants->sName, GOLD);
		if (szNote || aChoices.empty())
			ErrandRow(10, szNote ? szNote : "You have none with you", szNote ? IBLIS_MENU_RED : 0);
		for (size_t i = 0; i < aChoices.size(); i++)
			ErrandRow(ErrandChoiceRow((int)i, (int)aChoices.size()), (szNote ? "" : "Give him the ") + aItems[aChoices[i]].sName, S | BLUE);
	}
	ErrandRow(ERRAND_AGAIN_ROW, p->nWho == EP_WITCH || p->nWho == EP_BMAID ? "Hear her again" : "Hear him again", S);
	ErrandRow(ERRAND_FORGET_ROW, "Forget the errand", S);
	gpEngine->QuestMenuLine(22, "darkening:ui:stores.S_StartTalk.6", 0, C | S, -1);
	gpEngine->QuestMenuShow(MENU_ERRAND, 1, -1);   /* the wide box: a magic item's name is long */
}

static void ErrandEnd(const IblisQuestEvent *pEvent, QuestState &tState, int nWho, const char *szHow)
{
	Errand &e = tState.aErrands[nWho];
	ErrandLogLine(nWho, e, false);
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s: the errand %d %s", pEvent->szPlayerName, e.nErrand, szHow);
	const unsigned char nLast = e.nErrand;
	memset(&e, 0, sizeof(e));
	e.nLast = nLast;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	gpEngine->Log(szLine);
}
static bool ErrandTake(const ErrandItem &t)
{
	return gpEngine->UserTargetItem(t.u.nItemId) && gpEngine->SkillDestroyItem();
}
/* gold into his purse, and what it has no room for at his feet */
static void ErrandPay(const IblisQuestEvent *pEvent, int nGold)
{
	const int nLeft = nGold - gpEngine->UserGold(nGold);
	if (nLeft <= 0)
		return;
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.nGold = nLeft;
	gpEngine->QuestDrop(&tDrop, (pEvent->nX - pEvent->nOriginX) >> 1, ((pEvent->nY - pEvent->nOriginY) >> 1) + 1);
}
/* an item of the player's depth at his feet, unidentified as one that drops is */
static bool ErrandItemDrop(const IblisQuestEvent *pEvent, int nQuality, int nDeepest)
{
	IblisMonsterDrop tDrop;
	const unsigned int nSeed = GetTickCount() * 2654435761u ^ (unsigned int)time(NULL) ^ pEvent->nPlayerId;
	DarkeningDropFor(pEvent->nPlayerId);
	const int nMade = DarkeningErrandItem(&tDrop, DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel) + 4, nDeepest, pEvent->nDifficulty, nQuality, nSeed);
	DarkeningDropFor(0);
	if (!nMade || !gpEngine->QuestDrop(&tDrop, (pEvent->nX - pEvent->nOriginX) >> 1, ((pEvent->nY - pEvent->nOriginY) >> 1) + 1))
		return false;
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s's reward: %s, quality %d, level %d, %s", pEvent->szPlayerName, tDrop.szItem, tDrop.nQuality, tDrop.nItemLevel,
	    tDrop.szUnique ? tDrop.szUnique : "no unique");
	gpEngine->Log(szLine);
	return true;
}
static int ErrandDeepest(const IblisQuestEvent *pEvent)
{
	QuestState tVisit;
	int nDeepest = 0;
	if (ReadState(pEvent->nPlayerId, 0, tVisit))
		for (int i = 1; i < 25; i++)
			if (tVisit.nVisited & (1u << i))
				nDeepest = i;
	return nDeepest;
}
static int ErrandRoll(int nRange)
{
	static unsigned int nSeed;
	if (!nSeed)
		nSeed = (unsigned int)time(NULL) * 2654435761u ^ GetTickCount();
	nSeed = nSeed * 1664525u + 1013904223u;
	return nRange > 0 ? (int)((nSeed >> 12) % (unsigned int)nRange) : 0;
}

/* a row of the errand's box chosen */
void ErrandMenu(const IblisQuestEvent *pEvent)
{
	Talk &t = TalkOf(pEvent->nPlayerId);
	const int nRow = pEvent->nExit;
	QuestState tState;
	if (t.nStore < 0 || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	const ErrandInfo *p = ErrandOpen(tState, kStores[t.nStore].szType);
	if (!p || nRow < 0 || nRow == 22) {
		ShowTalk(t, tState);
		return;
	}
	Errand &e = tState.aErrands[p->nWho];
	if (nRow == ERRAND_AGAIN_ROW) {
		CutLine(p->szAgain);
		ShowErrand(t, tState);
		return;
	}
	if (nRow == ERRAND_FORGET_ROW) {
		ErrandEnd(pEvent, tState, p->nWho, "given up");
		ShowTalk(t, tState);
		return;
	}
	std::vector<ErrandItem> aItems = ErrandItems();
	const int nDeepest = ErrandDeepest(pEvent);
	if (e.nErrand == ER_SALE) {
		if (nRow != ERRAND_GIVE_ROW)
			return;
		if (!gpEngine->UserGold(-ERRAND_SALE_GOLD)) {
			ShowErrand(t, tState, "You don't have enough gold");
			return;
		}
		const int nRoll = ErrandRoll(100);   /* from junk to unique (Claude's odds) */
		if (!ErrandItemDrop(pEvent, nRoll < 30 ? IBLIS_QUALITY_NORMAL : nRoll < 75 ? IBLIS_QUALITY_MAGIC : nRoll < 95 ? IBLIS_QUALITY_RARE : IBLIS_QUALITY_UNIQUE, nDeepest)) {
			ErrandPay(pEvent, ERRAND_SALE_GOLD);
			ShowErrand(t, tState);
			return;
		}
		ErrandEnd(pEvent, tState, p->nWho, "done");
		gpEngine->QuestMenuClose();   /* no questions: what it is lies at his feet */
		t.nStore = -1;
		return;
	}
	if (e.nErrand == ER_CARAVAN || e.nErrand == ER_LIST) {
		int aFound[5], nPay = 0;
		if (nRow != ERRAND_GIVE_ROW || ErrandMatch(e, aItems, aFound) != e.nCount) {
			ShowErrand(t, tState);
			return;
		}
		if (e.nErrand == ER_LIST && !ErrandItemDrop(pEvent, ErrandRoll(10) ? IBLIS_QUALITY_RARE : IBLIS_QUALITY_UNIQUE, nDeepest)
		    && !ErrandItemDrop(pEvent, IBLIS_QUALITY_RARE, nDeepest)) {
			ShowErrand(t, tState);
			return;
		}
		for (int i = 0; i < e.nCount && i < 5; i++) {
			const int nMost = pEvent->nDifficulty == 0 ? 30000 : 50000;   /* twice the most a shop here pays for one */
			const int nCost = aItems[aFound[i]].pThing->nCost;
			nPay += nCost > nMost ? nMost : nCost;
			ErrandTake(aItems[aFound[i]]);
		}
		if (e.nErrand == ER_CARAVAN) {   /* a shop pays half an item's price: twice that, and never nothing much for a beginner's three */
			const int nLeast = 50 * DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel);
			nPay = nPay < nLeast ? nLeast : nPay;
			ErrandPay(pEvent, nPay);
			char szLine[120];
			snprintf(szLine, sizeof(szLine), "quests: %s's cut: %d gold", pEvent->szPlayerName, nPay);
			gpEngine->Log(szLine);
		}
	} else {
		const std::vector<int> aChoices = ErrandChoices(e, aItems);
		int nChoice = -1;
		for (int i = 0; i < (int)aChoices.size(); i++)
			if (ErrandChoiceRow(i, (int)aChoices.size()) == nRow)
				nChoice = i;
		if (nChoice < 0)
			return;
		const ErrandItem &tItem = aItems[aChoices[nChoice]];
		const ErrandThing *pWants = ErrandWants(e, 0);
		const unsigned int nNew = e.nErrand == ER_ENCHANT ? gpEngine->UserItemBestAffix(tItem.u.nItemId, pWants->cPart == 's') : gpEngine->UserItemUpgrade(tItem.u.nItemId);
		char szLine[200];
		snprintf(szLine, sizeof(szLine), "quests: %s's %s (%u, %s) worked on: %u", pEvent->szPlayerName, tItem.sName.c_str(), tItem.u.nItemId, tItem.u.szCode, nNew);
		gpEngine->Log(szLine);
		if (!nNew) {
			ShowErrand(t, tState, "Nothing can be done with that");
			return;
		}
	}
	const char *szDone = p->szDone;
	ErrandEnd(pEvent, tState, p->nWho, "done");
	CutLine(szDone);
	ShowTalk(t, tState);
}

bool HasStoreBox();   /* darkening_quests.cpp, below */
/* the first talk of a visit to town: whether the person asks a favour, one visit in three when none of theirs is open; true when it was asked */
bool ErrandAsked(const IblisQuestEvent *pEvent, const Store &st)
{
	const int nWho = Errands().aIn.empty() ? -1 : ErrandPerson(st.szType);
	Talk &t = TalkOf(pEvent->nPlayerId);
	if (nWho < 0 || (t.nErrandAsked & (1 << nWho)) || !HasStoreBox() || gpEngine->nSize < (int)(offsetof(IblisEngine, UserItemBestAffix) + sizeof(void *)))
		return false;
	t.nErrandAsked |= 1 << nWho;
	QuestState tState;
	const int nDeepest = ErrandDeepest(pEvent);
	if (nDeepest < 2 || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aErrands[nWho].nErrand || ErrandRoll(3))
		return false;
	std::vector<const ErrandInfo *> aCan;
	for (const ErrandInfo &e : kErrands)   /* another than the last, where there is one */
		if (e.nWho == nWho && Errands().aIn.count(e.nErrand) && e.nErrand != tState.aErrands[nWho].nLast)
			aCan.push_back(&e);
	if (aCan.empty())
		return false;
	const ErrandInfo &tInfo = *aCan[ErrandRoll((int)aCan.size())];
	Errand e;
	memset(&e, 0, sizeof(e));
	e.nErrand = (unsigned char)tInfo.nErrand;
	e.nLast = tState.aErrands[nWho].nLast;
	/* what it asks for: things of up to the player's level; the enchantments low ones, "something easy" */
	const int nLevel = DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel);
	const int nWant = e.nErrand == ER_CARAVAN ? 3 : e.nErrand == ER_LIST ? 3 + ErrandRoll(3) : e.nErrand == ER_SALE ? 0 : 1;
	const std::vector<ErrandThing> &aThings = Errands().aThings;
	for (int i = 0; i < nWant; i++) {
		const char cKind = e.nErrand == ER_ENCHANT ? 'a' : e.nErrand == ER_LIST && i + 1 < nWant ? 'm' : 'b';
		std::vector<int> aFit;
		for (size_t k = 0; k < aThings.size(); k++) {
			const ErrandThing &r = aThings[k];
			if (r.cKind != cKind || r.cPart == 'x' || r.nLevel > (nLevel < 14 ? 14 : cKind == 'a' && nLevel > 24 ? 24 : nLevel))
				continue;
			if (cKind == 'b' && ((r.sCode[0] | 32) != 'd' || !DarkeningBaseDrops(r.sCode.c_str())))   /* a family by its first tier */
				continue;
			if ((e.nErrand == ER_WEAPON && r.cPart != 'w') || (e.nErrand == ER_ARMOUR && r.cPart != 'a'))
				continue;
			bool bAlready = false;
			for (int j = 0; j < i && cKind == 'b'; j++)
				bAlready |= e.aPick[j] == k;
			if (!bAlready)
				aFit.push_back((int)k);
		}
		if (aFit.empty())
			return false;
		e.aPick[e.nCount++] = (unsigned short)aFit[ErrandRoll((int)aFit.size())];
	}
	tState.aErrands[nWho] = e;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	CutLine(tInfo.szStart);
	std::string s = std::string("quests: ") + pEvent->szPlayerName + " asked an errand: " + tInfo.szTitle;
	for (int i = 0; i < e.nCount; i++)
		if (const ErrandThing *p = ErrandWants(e, i))
			s += (i ? ", " : ": ") + p->sName;
	gpEngine->Log(s.c_str());
	return true;
}
