/* The townspeople's errands (a cut quest, The Darkening 2's; rules/darkening/cut_quests.json Q_ERRANDS: docs/CUT_QUESTS.md): favours each of six people sometimes asks,
 * picked at random from their own, one open at a time for each of them, again and again. The first talk of a visit to town may open with one (one visit in three, once
 * the player has seen dungeon level 2). While it is open the person has a topic of its name, whose box says what is wanted and what the player has of it, takes the
 * things, says the reminder again or lets the errand go. In the quest log it is named with what is wanted.
 *
 * The pack's data/darkening/errands.txt (tools/errands.py) says which errands are in, and the things they may ask for: b a base (code, level, price, name, w or a),
 * f a family of monsters (Diablo's types, from-to, and its name), m a potion or a scroll (code, level, price, name), a an affix (p or s, its row's name, level, as shown). A thing wanted is a row's place in it; a base is wanted by
 * its family, any of the three tiers. Kept per character and difficulty in the quest state, aErrands.
 *
 * Part of darkening_quests.cpp, in its namespace. */
enum { ER_DEMON = 7, ER_BOOK = 12, ER_TRAVELLER = 13, ER_SCROLLS = 17, ER_DEVICE = 18, ER_FIGURINE = 6, ER_CLEARWATER = 9, ER_CHEST = 15, ER_DREAM = 1, ER_REAGENTS = 8, ER_BOUNTY = 14, ER_POTIONS = 16, ER_CARAVAN = 2, ER_WEAPON = 3, ER_ARMOUR = 4, ER_ENCHANT = 5, ER_LIST = 10, ER_SALE = 11 };   /* their order in cut_quests.json, from 1 */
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
	{ ER_FIGURINE, EP_SMITH, "Griswold's Figurine", "darkening:bsmith39", "darkening:bsmith40", "darkening:bsmith43" },
	{ ER_CLEARWATER, EP_HEALER, "Pepin's Clearwater", "darkening:healer34", "darkening:healer35", "darkening:healer36" },
	{ ER_CHEST, EP_TAVERN, "The Wanderer's Chest", "darkening:tavown33", "darkening:tavown34", 0 },
	{ ER_BOOK, EP_PEGBOY, "Wirt's Strange Book", "darkening:pegboy29", "darkening:pegboy30", "darkening:pegboy31" },
	{ ER_TRAVELLER, EP_TAVERN, "Ogden's Traveller", "darkening:tavown26", "darkening:tavown27", 0 },
	{ ER_SCROLLS, EP_WITCH, "Adria's Scrolls", "darkening:witch30", "darkening:witch31", "darkening:witch32" },
	{ ER_DEVICE, EP_WITCH, "Adria's Device", "darkening:witch33", "darkening:witch34", "darkening:witch37" },
	{ ER_DEMON, EP_HEALER, "Pepin's Demon", "darkening:healer28", "darkening:healer29", "darkening:healer30" },
	{ ER_DREAM, EP_BMAID, "Gillian's Dream", "darkening:bmaid29", "darkening:bmaid29", "darkening:bmaid30" },
	{ ER_REAGENTS, EP_HEALER, "Pepin's Reagents", "darkening:healer31", "darkening:healer32", "darkening:healer33" },
	{ ER_BOUNTY, EP_TAVERN, "Ogden's Bounty", "darkening:tavown30", "darkening:tavown31", "darkening:tavown32" },
	{ ER_POTIONS, EP_WITCH, "Adria's Reagents", "darkening:witch27", "darkening:witch28", "darkening:witch29" },
	{ ER_SALE, EP_PEGBOY, "Wirt's Bargain", "darkening:pegboy28", "darkening:pegboy28", 0 },
};
const char *const kErrandPeople[] = { "TOWN_SMITH", "TOWN_HEALER", "TOWN_TAVERN", "TOWN_WITCH", "TOWN_BMAID", "TOWN_PEGBOY" };
enum { MENU_ERRAND = 200, ERRAND_TOPIC = 30000, ERRAND_GIVE_ROW = 16, ERRAND_AGAIN_ROW = 18, ERRAND_FORGET_ROW = 20, ERRAND_SALE_GOLD = 1000, ERRAND_FLASKS = 3, STAT_NEWSKILLS = 5, STAT_INDESTRUCTIBLE = 152,
	MT_BALROG_FIRST = 85, MT_BALROG_LAST = 88 };   /* enums.h: the Slayer, the Guardian, the Vortex Lord and the Balrog */

const char *const kReagents = "drg", *const kHorn = "dbh", *const kAdriasPotion = "dap",
    *const kFigurine = "dif", *const kFlask = "dwf", *const kClearwater = "dwc", *const kKey = "dwk",
    *const kTomeShut = "dt1", *const kTome = "dt2", *const kEyepiece = "dce", *const kDevice = "dav";
/* what a character has had of the errands in a difficulty, in aCut[CQ_ERRANDS].nVar1: Adria's potion for sale; the two that give a skill point, once each */
enum { EF_POTION = 1, EF_TAUGHT = 2, EF_TOME = 4 };
struct ErrandThing {
	char cKind;   /* b, m, a, f */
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
		else if ((f[0] == "b" || f[0] == "m" || f[0] == "a" || f[0] == "f") && f.size() >= 6) {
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
	if (pWants && (e.nErrand == ER_WEAPON || e.nErrand == ER_ARMOUR || e.nErrand == ER_ENCHANT || e.nErrand == ER_FIGURINE))
		s += (pWants->cKind == 'a' ? std::string(":") + pWants->cPart + ":" : std::string(":")) + pWants->sCode;
	if (pWants && e.nErrand == ER_DREAM)
		s += ":" + pWants->sName;
	if (e.nErrand == ER_SCROLLS && pWants)
		s += ":" + pWants->sName;
	if (e.nErrand == ER_DEMON && e.nStep)
		s += ":D";
	if (e.nErrand == ER_TRAVELLER && e.nStep)
		s += e.nStep == 1 ? ":O" : ":B";
	if (e.nErrand == ER_DEVICE && e.nStep)
		s += ":S";
	if (e.nErrand == ER_CLEARWATER || (e.nErrand == ER_FIGURINE && !e.nStep) || (e.nErrand == ER_BOOK && e.nStep) || (e.nErrand == ER_DEVICE && !e.nStep) || (e.nErrand == ER_TRAVELLER && !e.nStep))
		s += ":L" + std::to_string(e.aPick[1]);
	if (e.nErrand == ER_CHEST)
		s += e.nStep ? ":C" + std::to_string(e.aPick[2]) : ":L" + std::to_string(e.aPick[1]);
	const char *szName;
	int nLevel;
	if (e.nErrand == ER_BOUNTY && DarkeningBountyRow(e.aPick[0], &szName, &nLevel))
		s += std::string(":") + szName;
	gpEngine->QuestLogSet(s.c_str(), 50 + nWho, bShown, p->szStart, p->szStart, 5);
}
void ErrandLog(const QuestState &tState)
{
	for (int i = 0; i < 6 && !Errands().aIn.empty(); i++)
		ErrandLogLine(i, tState.aErrands[i], true);
}

static bool ErrandDraw(Errand &e, char cKind, int nLevel, int nDeepest);
static const char *CutVoice(const char *szClass, int nLine);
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
			if ((r.cKind == 'b' || r.cKind == 'm') && !_stricmp(r.sCode.c_str(), aItems[i].szCode))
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
/* how many scrolls of the spell Adria studies he has; with bTake those she wants go */
static bool ErrandTake(const ErrandItem &t);
static int ErrandScrolls(const Errand &e, bool bTake)
{
	int n = 0;
	const ErrandThing *p = ErrandWants(e, 0);
	for (const ErrandItem &t : ErrandItems())
		if (p && t.pThing && t.pThing->cKind == 'm' && t.pThing->sName == p->sName && (!bTake || (n < e.aPick[1] && ErrandTake(t))))
			n++;
	return n;
}
/* the unique szUnique among what he wears and carries: its id and whether he wears it, or 0 */
static unsigned int ErrandUnique(const char *szUnique, bool *pbWorn)
{
	IblisUserItem aItems[128];
	const int n = gpEngine->UserItems(aItems, 128);
	for (int i = 0; i < n && i < 128; i++) {
		IblisUserItemInfo tInfo;
		memset(&tInfo, 0, sizeof(tInfo));
		tInfo.nSize = sizeof(tInfo);
		if (aItems[i].nQuality != IBLIS_QUALITY_UNIQUE || aItems[i].nPlace > 1 || !gpEngine->UserItemInfo(aItems[i].nItemId, &tInfo) || strcmp(tInfo.szUnique, szUnique))
			continue;
		if (pbWorn)
			*pbWorn = aItems[i].nPlace == 0;
		return aItems[i].nItemId;
	}
	return 0;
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
		if (e.nErrand == ER_DEVICE) {   /* the staff goes into the making: none rarer than a magic one */
			if (ErrandFamily(*p, *t.pThing) && t.u.nQuality <= IBLIS_QUALITY_MAGIC)
				aOut.push_back((int)k);
			continue;
		}
		if (p->cKind == 'b' ? ErrandFamily(*p, *t.pThing) && (e.nErrand == ER_FIGURINE ? !gpEngine->UserItemTotal(t.u.nItemId, STAT_INDESTRUCTIBLE) : tolower((unsigned char)t.pThing->sCode[0]) != 'f')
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
	if (e.nErrand == ER_CARAVAN || e.nErrand == ER_LIST || (e.nErrand == ER_BOOK && !e.nStep)) {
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
	} else if (e.nErrand == ER_REAGENTS || e.nErrand == ER_POTIONS) {
		const int nHas = gpEngine->QuestPlayerItem(kReagents, 0);
		ErrandRow(8, "Vials of Reagents: " + std::to_string(nHas) + " of " + std::to_string(e.aPick[0]), nHas >= e.aPick[0] ? BLUE : GOLD);
		ErrandRow(10, "The monsters below carry them", 0);
		if (nHas >= e.aPick[0])
			ErrandRow(ERRAND_GIVE_ROW, "Hand them over", S);
	} else if (e.nErrand == ER_BOUNTY) {
		const char *szName;
		int nLevel;
		if (DarkeningBountyRow(e.aPick[0], &szName, &nLevel)) {
			ErrandRow(8, std::string("Slay ") + szName, GOLD);
			ErrandRow(10, "on level " + std::to_string(nLevel) + " of the dungeon, and bring its horn", 0);
		}
		if (gpEngine->QuestPlayerItem(kHorn, 0) > 0)
			ErrandRow(ERRAND_GIVE_ROW, "Show him the horn", S);
	} else if (e.nErrand == ER_FIGURINE && !e.nStep) {
		ErrandRow(8, "Find the Iron Figurine", GOLD);
		ErrandRow(10, "It lies somewhere on level " + std::to_string(e.aPick[1]) + " of the dungeon", 0);
		if (gpEngine->QuestPlayerItem(kFigurine, 0) > 0)
			ErrandRow(ERRAND_GIVE_ROW, "Give him the figurine", S);
	} else if (e.nErrand == ER_CLEARWATER) {
		const int nFull = gpEngine->QuestPlayerItem(kClearwater, 0), nEmpty = gpEngine->QuestPlayerItem(kFlask, 0);
		ErrandRow(8, "Flasks of Clearwater: " + std::to_string(nFull) + " of " + std::to_string((int)ERRAND_FLASKS), nFull >= ERRAND_FLASKS ? BLUE : GOLD);
		ErrandRow(10, "The pool is on level " + std::to_string(e.aPick[1]) + " of the dungeon", 0);
		if (nFull >= ERRAND_FLASKS)
			ErrandRow(ERRAND_GIVE_ROW, "Hand them over", S);
		else if (nFull + nEmpty < ERRAND_FLASKS)
			ErrandRow(ERRAND_GIVE_ROW, "Ask for new flasks", S);
	} else if (e.nErrand == ER_BOOK) {
		ErrandRow(8, "Find a Crystal Eyepiece", GOLD);
		ErrandRow(10, "One lies somewhere on level " + std::to_string(e.aPick[1]) + " of the dungeon", 0);
		if (gpEngine->QuestPlayerItem(kTomeShut, 0) < 1)
			ErrandRow(ERRAND_GIVE_ROW, "Ask for the book again", S);
	} else if (e.nErrand == ER_DEMON) {
		ErrandRow(8, e.nStep ? "The demon is dead" : "Slay the demon in the villager's house", e.nStep ? BLUE : GOLD);
		ErrandRow(10, "The house east of his, a barrel by its door", 0);
		if (e.nStep)
			ErrandRow(ERRAND_GIVE_ROW, "Tell him it is dead", S);
	} else if (e.nErrand == ER_TRAVELLER) {
		ErrandRow(8, !e.nStep ? "Find the traveller" : e.nStep == 1 ? "Show Ogden the Traveller's Axe" : "Slay a Balrog with the axe in hand", GOLD);
		ErrandRow(10, !e.nStep ? "He was last seen near level " + std::to_string(e.aPick[1]) + " of the dungeon" : e.nStep == 1 ? "Have it with you when you speak to him" : "There are always some on level 13", 0);
	} else if (pWants && e.nErrand == ER_SCROLLS) {
		const int nHas = ErrandScrolls(e, false);
		ErrandRow(8, pWants->sName, GOLD);
		ErrandRow(10, "You have " + std::to_string(nHas) + " of the " + std::to_string(e.aPick[1]) + " she needs", nHas >= e.aPick[1] ? BLUE : 0);
		if (nHas >= e.aPick[1])
			ErrandRow(ERRAND_GIVE_ROW, "Hand them over", S);
	} else if (e.nErrand == ER_DEVICE && !e.nStep) {
		ErrandRow(8, "Find the Strange Device", GOLD);
		ErrandRow(10, "It lies somewhere on level " + std::to_string(e.aPick[1]) + " of the dungeon", 0);
		if (gpEngine->QuestPlayerItem(kDevice, 0) > 0)
			ErrandRow(ERRAND_GIVE_ROW, "Give her the device", S);
	} else if (e.nErrand == ER_CHEST) {
		ErrandRow(8, e.nStep ? "Open the Wanderer's Chest" : "Find the Wanderer's Key", GOLD);
		ErrandRow(10, "It is somewhere on level " + std::to_string(e.aPick[e.nStep ? 2 : 1]) + " of the dungeon", 0);
	} else if (pWants && e.nErrand == ER_DREAM) {
		ErrandRow(8, "Slay with your bare hands", 0);
		ErrandRow(10, pWants->sName, GOLD);
	} else if (pWants) {
		const std::vector<int> aChoices = ErrandChoices(e, aItems);
		ErrandRow(6, e.nErrand == ER_ENCHANT ? "A magic item with the enchantment" : e.nErrand == ER_FIGURINE ? "To join with the metal:" : e.nErrand == ER_DEVICE ? "To hold the crystal, plain or magic:" : "To improve, plain or magic:", 0);
		ErrandRow(8, (pWants->cPart == 's' && pWants->cKind == 'a' ? "of " : "") + pWants->sName, GOLD);
		if (szNote || aChoices.empty())
			ErrandRow(10, szNote ? szNote : "You have none with you", szNote ? IBLIS_MENU_RED : 0);
		for (size_t i = 0; i < aChoices.size(); i++)
			ErrandRow(ErrandChoiceRow((int)i, (int)aChoices.size()), (szNote ? "" : e.nErrand == ER_DEVICE ? "Give her the " : "Give him the ") + aItems[aChoices[i]].sName, S | BLUE);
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
static bool ErrandItemDrop(const IblisQuestEvent *pEvent, int nQuality, int nDeepest, int nAside = 0)
{
	IblisMonsterDrop tDrop;
	const unsigned int nSeed = GetTickCount() * 2654435761u ^ (unsigned int)time(NULL) ^ pEvent->nPlayerId;
	DarkeningDropFor(pEvent->nPlayerId);
	const int nMade = DarkeningErrandItem(&tDrop, DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel) + 4, nDeepest, pEvent->nDifficulty, nQuality, nSeed + 7919u * nAside);
	DarkeningDropFor(0);
	if (!nMade || !gpEngine->QuestDrop(&tDrop, ((pEvent->nX - pEvent->nOriginX) >> 1) + nAside, ((pEvent->nY - pEvent->nOriginY) >> 1) + 1))
		return false;
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: %s's reward: %s, quality %d, level %d, %s", pEvent->szPlayerName, tDrop.szItem, tDrop.nQuality, tDrop.nItemLevel,
	    tDrop.szUnique ? tDrop.szUnique : "no unique");
	gpEngine->Log(szLine);
	return true;
}
/* a thing with no powers of its own, beside where the event is */
static void ErrandPlain(const IblisQuestEvent *pEvent, const char *szItem, int nAside)
{
	IblisMonsterDrop tDrop = {};
	tDrop.nSize = sizeof(tDrop);
	tDrop.nDifficulty = pEvent->nDifficulty;
	tDrop.szItem = szItem;
	tDrop.nItemLevel = 1;
	tDrop.nQuality = IBLIS_QUALITY_NORMAL;
	gpEngine->QuestDrop(&tDrop, ((pEvent->nX - pEvent->nOriginX) >> 1) + nAside, ((pEvent->nY - pEvent->nOriginY) >> 1) + 1);
}
/* Pepin's flasks: into the pack, or at the player's feet where there is no room */
static void ErrandFlasks(const IblisQuestEvent *pEvent, const char *szItem, int nCount)
{
	for (; nCount > 0; nCount--) {
		IblisGiveItem tGive;
		memset(&tGive, 0, sizeof(tGive));
		tGive.nSize = sizeof(tGive);
		tGive.szItem = szItem;
		tGive.nItemLevel = 1;
		tGive.nQuality = IBLIS_QUALITY_NORMAL;
		tGive.bIdentified = 1;
		if (!gpEngine->QuestGiveItem(&tGive))
			ErrandPlain(pEvent, szItem, nCount - 2);
	}
}
/* "worthy of the Warriors of Heaven": five to each attribute for each tier of its base, and it can't break */
static unsigned int ErrandHeaven(const ErrandItem &tItem)
{
	const int nTier = (tItem.pThing->sCode[0] | 32) - 'd' + 1, nMore = 5 * (nTier < 1 ? 1 : nTier > 3 ? 3 : nTier);
	const int anStats[5] = { 0, 1, 2, 3, STAT_INDESTRUCTIBLE };   /* itemstatcost.txt: strength, energy, dexterity, vitality */
	const int anValues[5] = { nMore, nMore, nMore, nMore, 1 };
	return gpEngine->UserItemAddPowers(tItem.u.nItemId, 5, anStats, anValues);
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

static unsigned int SeedOf(const IblisQuestEvent *pEvent);   /* darkening_quests.cpp */
static int ErrandLevel(int nDeepest, int nNot);
static std::map<unsigned int, std::set<int>> &ErrandLaid();
/* Wirt's book and a crystal eyepiece both his: it can be read, and the errand is over; true when so */
static bool ErrandTomeOpens(const IblisQuestEvent *pEvent, QuestState &tState)
{
	const Errand &e = tState.aErrands[EP_PEGBOY];
	if (e.nErrand != ER_BOOK || !e.nStep || gpEngine->QuestPlayerItem(kTomeShut, 0) < 1 || gpEngine->QuestPlayerItem(kEyepiece, 0) < 1)
		return false;
	gpEngine->QuestPlayerItem(kTomeShut, 1);
	gpEngine->QuestPlayerItem(kEyepiece, 1);
	ErrandFlasks(pEvent, kTome, 1);
	tState.aCut[CQ_ERRANDS].nVar1 |= EF_TOME;
	gpEngine->QuestSoundLater("darkening:questdon", 10);
	gpEngine->UserMessageText("With the eyepiece, the book can be read");
	ErrandEnd(pEvent, tState, EP_PEGBOY, "done");
	return true;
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
		CutLine(e.nErrand == ER_BOOK && e.nStep ? "darkening:pegboy31" : e.nErrand == ER_TRAVELLER && e.nStep > 1 ? "darkening:tavown29" : e.nErrand == ER_DEVICE && e.nStep ? "darkening:witch36" : e.nErrand == ER_FIGURINE && e.nStep ? "darkening:bsmith42" : e.nErrand == ER_CHEST && e.nStep ? "darkening:tavown35" : p->szAgain);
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
	if (e.nErrand == ER_DREAM || e.nErrand == ER_CHEST || e.nErrand == ER_TRAVELLER)
		return;
	if (e.nErrand == ER_DEMON) {
		if (nRow != ERRAND_GIVE_ROW || !e.nStep) {
			ShowErrand(t, tState);
			return;
		}
		ErrandPay(pEvent, 200 * DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel));
		const char *szThanks = p->szDone;
		ErrandEnd(pEvent, tState, p->nWho, "done");
		CutLine(szThanks);
		ShowTalk(t, tState);
		return;
	}
	if (e.nErrand == ER_BOOK && e.nStep) {
		if (nRow == ERRAND_GIVE_ROW && gpEngine->QuestPlayerItem(kTomeShut, 0) < 1) {
			ErrandFlasks(pEvent, kTomeShut, 1);
			if (ErrandTomeOpens(pEvent, tState)) {
				ShowTalk(t, tState);
				return;
			}
		}
		ShowErrand(t, tState);
		return;
	}
	if (e.nErrand == ER_BOOK) {   /* his things for the book, which wants an eyepiece to be read */
		int aFound[5];
		if (nRow != ERRAND_GIVE_ROW || ErrandMatch(e, aItems, aFound) != e.nCount) {
			ShowErrand(t, tState);
			return;
		}
		for (int i = 0; i < e.nCount && i < 5; i++)
			ErrandTake(aItems[aFound[i]]);
		ErrandFlasks(pEvent, kTomeShut, 1);
		ErrandLogLine(p->nWho, e, false);
		memset(e.aPick, 0, sizeof(e.aPick));
		e.nCount = 0;
		e.nStep = 1;
		e.aPick[1] = (unsigned short)ErrandLevel(nDeepest, 0);
		ErrandLaid()[SeedOf(pEvent)].erase(e.nErrand * 32 + e.aPick[1]);
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		gpEngine->Log("quests: Wirt's book is the player's");
		CutLine(p->szDone);
		ShowErrand(t, tState);
		return;
	}
	if (e.nErrand == ER_DEVICE && !e.nStep) {   /* its crystal, and then the staff to focus it: a War Staff, which the Crystal-Bound Staff is */
		const std::vector<ErrandThing> &aThings = Errands().aThings;
		size_t k = 0;
		while (k < aThings.size() && (aThings[k].cKind != 'b' || _stricmp(aThings[k].sCode.c_str(), "d9b")))
			k++;
		if (nRow != ERRAND_GIVE_ROW || k == aThings.size() || gpEngine->QuestPlayerItem(kDevice, 0) < 1) {
			ShowErrand(t, tState);
			return;
		}
		gpEngine->QuestPlayerItem(kDevice, 1);
		ErrandLogLine(p->nWho, e, false);
		e.aPick[0] = (unsigned short)k;
		e.nCount = 1;
		e.nStep = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		gpEngine->Log("quests: Adria has the Strange Device");
		CutLine("darkening:witch35");
		ShowErrand(t, tState);
		return;
	}
	if (e.nErrand == ER_SCROLLS) {   /* what she has learnt from them she teaches: a skill point, as these classes have no spellbooks (docs/CLASS_TREES.md) */
		if (nRow != ERRAND_GIVE_ROW || ErrandScrolls(e, false) < e.aPick[1] || !gpEngine->UserAddStat(STAT_NEWSKILLS, 1)) {
			ShowErrand(t, tState);
			return;
		}
		ErrandScrolls(e, true);
		tState.aCut[CQ_ERRANDS].nVar1 |= EF_TAUGHT;
		gpEngine->Log("quests: Adria has taught him: a skill point");
	}
	if (e.nErrand == ER_FIGURINE && !e.nStep) {   /* its metal, and then the right item to join with it */
		if (nRow != ERRAND_GIVE_ROW || gpEngine->QuestPlayerItem(kFigurine, 0) < 1) {
			ShowErrand(t, tState);
			return;
		}
		Errand tNext = e;
		if (!ErrandDraw(tNext, 'b', DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel), nDeepest))
			return;
		gpEngine->QuestPlayerItem(kFigurine, 1);
		ErrandLogLine(p->nWho, e, false);
		e = tNext;
		e.nStep = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		gpEngine->Log("quests: Griswold has the Iron Figurine");
		CutLine("darkening:bsmith41");
		ShowErrand(t, tState);
		return;
	}
	if (e.nErrand == ER_CLEARWATER) {
		int nFull = gpEngine->QuestPlayerItem(kClearwater, 0);
		if (nRow != ERRAND_GIVE_ROW || nFull < ERRAND_FLASKS) {
			if (nRow == ERRAND_GIVE_ROW)
				ErrandFlasks(pEvent, kFlask, ERRAND_FLASKS - nFull - gpEngine->QuestPlayerItem(kFlask, 0));
			ShowErrand(t, tState);
			return;
		}
		while (nFull-- > 0)
			gpEngine->QuestPlayerItem(kClearwater, 1);
		static const char *const kElixirs[4] = { "d57", "d58", "d59", "d5a" };   /* Strength, Magic, Dexterity, Vitality */
		ErrandPlain(pEvent, kElixirs[ErrandRoll(4) & 3], 0);
	} else
	if (e.nErrand == ER_REAGENTS || e.nErrand == ER_POTIONS) {
		if (nRow != ERRAND_GIVE_ROW || gpEngine->QuestPlayerItem(kReagents, 0) < e.aPick[0]) {
			ShowErrand(t, tState);
			return;
		}
		if (e.nErrand == ER_REAGENTS && !ErrandItemDrop(pEvent, IBLIS_QUALITY_MAGIC, nDeepest)) {
			ShowErrand(t, tState);
			return;
		}
		for (int i = 0; i < e.aPick[0]; i++)
			gpEngine->QuestPlayerItem(kReagents, 1);
		if (e.nErrand == ER_POTIONS) {   /* a sample, and she sells it from the player's next visit to town */
			for (int i = 0; i < 3; i++)
				ErrandPlain(pEvent, kAdriasPotion, i - 1);
			tState.aCut[CQ_ERRANDS].nVar1 |= EF_POTION;
		}
	} else if (e.nErrand == ER_BOUNTY) {
		if (nRow != ERRAND_GIVE_ROW || gpEngine->QuestPlayerItem(kHorn, 0) < 1) {
			ShowErrand(t, tState);
			return;
		}
		gpEngine->QuestPlayerItem(kHorn, 1);
		ErrandPay(pEvent, 150 * DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel));
	} else if (e.nErrand == ER_CARAVAN || e.nErrand == ER_LIST) {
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
	} else if (e.nErrand != ER_SCROLLS) {
		const std::vector<int> aChoices = ErrandChoices(e, aItems);
		int nChoice = -1;
		for (int i = 0; i < (int)aChoices.size(); i++)
			if (ErrandChoiceRow(i, (int)aChoices.size()) == nRow)
				nChoice = i;
		if (nChoice < 0)
			return;
		const ErrandItem &tItem = aItems[aChoices[nChoice]];
		const ErrandThing *pWants = ErrandWants(e, 0);
		const unsigned int nNew = e.nErrand == ER_ENCHANT ? gpEngine->UserItemBestAffix(tItem.u.nItemId, pWants->cPart == 's')
		    : e.nErrand == ER_DEVICE ? (unsigned int)gpEngine->UserItemBecome(tItem.u.nItemId, "e9b", 49, "Crystal-Bound Staff")
		    : e.nErrand == ER_FIGURINE ? ErrandHeaven(tItem) : gpEngine->UserItemUpgrade(tItem.u.nItemId);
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

bool HasStoreBox();   /* darkening_quests.cpp, below, and the next */
/* the games whose Wanderer's Chest is open, and the errands' things a game has laid already (errand * 32 + dungeon level) */
static std::set<unsigned int> &ErrandChests()
{
	static std::set<unsigned int> tChests;
	return tChests;
}
static std::map<unsigned int, std::set<int>> &ErrandLaid()
{
	static std::map<unsigned int, std::set<int>> tLaid;
	return tLaid;
}
/* a level entered that one of the errands has something on: laid there once a game, on a free place */
static void ErrandLay(const IblisQuestEvent *pEvent, const QuestState &tState, int nDungeon)
{
	for (int i = 0; i < 6; i++) {
		const Errand &e = tState.aErrands[i];
		const char *szItem = 0, *szObject = 0;
		int nThing = e.nErrand;
		if (e.nErrand == ER_FIGURINE && !e.nStep && e.aPick[1] == nDungeon && gpEngine->QuestPlayerItem(kFigurine, 0) < 1)
			szItem = kFigurine;
		if (e.nErrand == ER_CHEST && !e.nStep && e.aPick[1] == nDungeon)
			szItem = kKey;
		if (e.nErrand == ER_BOOK && e.nStep && e.aPick[1] == nDungeon && gpEngine->QuestPlayerItem(kEyepiece, 0) < 1)
			szItem = kEyepiece;
		if (e.nErrand == ER_DEVICE && !e.nStep && e.aPick[1] == nDungeon && gpEngine->QuestPlayerItem(kDevice, 0) < 1)
			szItem = kDevice;
		if (e.nErrand == ER_TRAVELLER && !e.nStep && e.aPick[1] == nDungeon)
			szObject = "darkening:traveller";
		if (e.nErrand == ER_CHEST && e.aPick[2] == nDungeon)
			szObject = "darkening:wanderers_chest", nThing = 31;
		if (e.nErrand == ER_CLEARWATER && e.aPick[1] == nDungeon)
			szObject = "darkening:clearwater";
		if ((!szItem && !szObject) || !ErrandLaid()[SeedOf(pEvent)].insert(nThing * 32 + nDungeon).second)
			continue;
		int nX, nY, nMade = 0;
		if (DarkeningErrandSpot(pEvent->nLevelId, SeedOf(pEvent), pEvent->nDifficulty, szItem ? 3 : 5, nThing, &nX, &nY)) {
			if (szObject)
				nMade = gpEngine->QuestObjectAdd(szObject, nX, nY);
			else {
				IblisMonsterDrop tDrop = {};
				tDrop.nSize = sizeof(tDrop);
				tDrop.nDifficulty = pEvent->nDifficulty;
				tDrop.szItem = szItem;
				tDrop.nItemLevel = 1;
				tDrop.nQuality = IBLIS_QUALITY_NORMAL;
				nMade = gpEngine->QuestDrop(&tDrop, nX, nY);
			}
		}
		char szLine[160];
		snprintf(szLine, sizeof(szLine), "quests: %s on level %d at %d,%d%s", szItem ? szItem : szObject, nDungeon, nX, nY, nMade ? "" : " could not be made");
		gpEngine->Log(szLine);
	}
}
static std::map<unsigned int, std::set<int>> &ErrandEntered();
/* the traveller's axe found, a Balrog there is in every game until it has tasted one's blood: Blackskull on his level, 13, and his kind with him */
static void ErrandBalrog(const IblisQuestEvent *pEvent)
{
	const char *szName;
	int nLevel;
	for (int u = 0; u < 200; u++)
		if (DarkeningBountyRow(u, &szName, &nLevel) && !strcmp(szName, "Blackskull") && !ErrandEntered()[SeedOf(pEvent)].count(nLevel))
			DarkeningBountySet(SeedOf(pEvent), pEvent->nDifficulty, u);
}
/* the pool fills what flasks he has; the key opens the chest */
static void ErrandUse(const IblisQuestEvent *pEvent, QuestState &tState)
{
	if (strstr(pEvent->szObject, "clearwater")) {
		int n = 0;
		while (gpEngine->QuestPlayerItem(kFlask, 0) > 0 && gpEngine->QuestPlayerItem(kFlask, 1) > 0)
			n++;
		ErrandFlasks(pEvent, kClearwater, n);
		return;
	}
	Errand &e = tState.aErrands[EP_TAVERN];
	if (strstr(pEvent->szObject, "darkening:traveller")) {   /* his weapon, beside him */
		if (e.nErrand != ER_TRAVELLER || e.nStep)
			return;
		IblisMonsterDrop tAxe = {};
		tAxe.nSize = sizeof(tAxe);
		tAxe.nDifficulty = pEvent->nDifficulty;
		tAxe.szItem = "d86";
		tAxe.nItemLevel = 30;
		tAxe.nQuality = IBLIS_QUALITY_UNIQUE;
		tAxe.szUnique = "The Traveller's Axe";
		if (!gpEngine->QuestDrop(&tAxe, (pEvent->nX - pEvent->nOriginX) >> 1, ((pEvent->nY - pEvent->nOriginY) >> 1) + 1))
			return;
		ErrandLogLine(EP_TAVERN, e, false);
		e.nStep = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		ErrandBalrog(pEvent);
		gpEngine->Log("quests: the traveller's axe lies by him");
		return;
	}
	if (!strstr(pEvent->szObject, "wanderers_chest") || ErrandChests().count(SeedOf(pEvent)))
		return;
	if (e.nErrand != ER_CHEST || gpEngine->QuestPlayerItem(kKey, 0) < 1) {
		gpEngine->QuestSound(CutVoice(pEvent->szPlayerClass, 13));   /* "I can't do that" */
		return;
	}
	gpEngine->QuestPlayerItem(kKey, 1);
	ErrandChests().insert(SeedOf(pEvent));
	const int nDeepest = ErrandDeepest(pEvent);
	if (!ErrandItemDrop(pEvent, IBLIS_QUALITY_UNIQUE, nDeepest))
		ErrandItemDrop(pEvent, IBLIS_QUALITY_RARE, nDeepest);
	for (int i = -1; i <= 1; i++) {
		IblisMonsterDrop tGold = {};
		tGold.nSize = sizeof(tGold);
		tGold.nDifficulty = pEvent->nDifficulty;
		tGold.nGold = (10 + ErrandRoll(11)) * DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel);
		gpEngine->QuestDrop(&tGold, ((pEvent->nX - pEvent->nOriginX) >> 1) + i, ((pEvent->nY - pEvent->nOriginY) >> 1) + 2);
	}
	gpEngine->QuestSoundLater("darkening:questdon", 10);
	ErrandEnd(pEvent, tState, EP_TAVERN, "done");
}
/* a dungeon level about as deep as the player has been, but not nNot */
static int ErrandLevel(int nDeepest, int nNot)
{
	const int nLast = nDeepest + 1 > 15 ? 15 : nDeepest + 1, nFirst = nLast > 5 ? nLast - 4 : 1;
	int n;
	do
		n = nFirst + ErrandRoll(nLast - nFirst + 1);
	while (n == nNot);
	return n;
}

/* the types of a family of monsters ("4-7 12-15"): whether a type is of it, and whether one may be met about as deep as the player has been */
static bool ErrandIsFamily(const ErrandThing &r, int nType)
{
	for (const char *p = r.sCode.c_str(); *p;) {
		int nFrom, nTo, n = 0;
		if (sscanf(p, "%d-%d%n", &nFrom, &nTo, &n) != 2)
			break;
		if (nType >= nFrom && nType <= nTo)
			return true;
		for (p += n; *p == ' '; p++)
			;
	}
	return false;
}
static bool ErrandFamilyNear(const ErrandThing &r, int nDeepest)
{
	for (int nType = 0; nType < 110; nType++)
		for (int d = nDeepest > 4 ? nDeepest - 3 : 1; ErrandIsFamily(r, nType) && d <= nDeepest && d <= 15; d++)
			if (DarkeningTypeAt(nType, d))
				return true;
	return false;
}
/* one more thing for an errand to want, of a kind and of up to a level */
static bool ErrandDraw(Errand &e, char cKind, int nLevel, int nDeepest)
{
	const std::vector<ErrandThing> &aThings = Errands().aThings;
	std::vector<int> aFit;
	for (size_t k = 0; k < aThings.size(); k++) {
		const ErrandThing &r = aThings[k];
		if (r.cKind != cKind || r.cPart == 'x' || r.nLevel > (nLevel < 14 ? 14 : cKind == 'a' && nLevel > 24 ? 24 : nLevel))
			continue;
		if (cKind == 'b' && ((r.sCode[0] | 32) != 'd' || !DarkeningBaseDrops(r.sCode.c_str())))   /* a family by its first tier */
			continue;
		if (e.nErrand == ER_SCROLLS && (r.sName.compare(0, 10, "Scroll of ") || r.sName == "Scroll of Identify" || r.sName == "Scroll of Town Portal"))
			continue;
		if (cKind == 'f' && !ErrandFamilyNear(r, nDeepest))
			continue;
		if ((e.nErrand == ER_WEAPON && r.cPart != 'w') || (e.nErrand == ER_ARMOUR && r.cPart != 'a'))
			continue;
		bool bAlready = false;
		for (int j = 0; j < e.nCount && cKind == 'b'; j++)
			bAlready |= e.aPick[j] == k;
		if (!bAlready)
			aFit.push_back((int)k);
	}
	if (aFit.empty() || e.nCount > 4)
		return false;
	e.aPick[e.nCount++] = (unsigned short)aFit[ErrandRoll((int)aFit.size())];
	return true;
}
/* the dungeon levels entered in a game, by its seed */
static std::map<unsigned int, std::set<int>> &ErrandEntered()
{
	static std::map<unsigned int, std::set<int>> tEntered;
	return tEntered;
}
/* Ogden's creature: a unique this game has on a level nobody has entered in it, down to one below the deepest the player has seen */
static int ErrandBounty(const IblisQuestEvent *pEvent, int nDeepest)
{
	std::vector<int> aLevels;
	for (int d = nDeepest > 6 ? nDeepest - 5 : 2; d <= nDeepest + 1 && d <= 15; d++)
		if (!ErrandEntered()[SeedOf(pEvent)].count(d))
			aLevels.push_back(d);
	while (!aLevels.empty()) {
		const int i = ErrandRoll((int)aLevels.size());
		int anUniques[32];
		const int n = DarkeningBountyPlanned(aLevels[i], SeedOf(pEvent), pEvent->nDifficulty, anUniques, 32);
		if (n > 0)
			return anUniques[ErrandRoll(n)];
		aLevels.erase(aLevels.begin() + i);
	}
	return -1;
}
/* the sick villager's house: its door open while the demon is wanted, and the games it has been open in, for its rooms are filled once */
static std::set<unsigned int> &ErrandHouses()
{
	static std::set<unsigned int> tHouses;
	return tHouses;
}
static int ErrandHouseLevel()
{
	return gpEngine->LevelIdByName("Darkening - The Sick Villager's House");
}
void ErrandHouse(const QuestState &tState)
{
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram"), nHouse = ErrandHouseLevel();
	if (nHouse <= 0 || tState.aErrands[EP_HEALER].nErrand != ER_DEMON || tState.aErrands[EP_HEALER].nStep)
		return;
	gpEngine->ExitSet(nTown, 8, nHouse);
	gpEngine->ExitSet(nHouse, 0, nTown);
}
/* a game begins: Ogden's creature is on its level in it, if the bounty is still open */
void ErrandGame(const IblisQuestEvent *pEvent)
{
	QuestState tState;
	ErrandEntered().erase(SeedOf(pEvent));
	ErrandLaid().erase(SeedOf(pEvent));
	ErrandChests().erase(SeedOf(pEvent));
	if (!CutQuestsOn())
		return;
	DarkeningBountySet(SeedOf(pEvent), pEvent->nDifficulty, -1);
	ErrandHouses().erase(SeedOf(pEvent));
	DarkeningHouseSet(SeedOf(pEvent), pEvent->nDifficulty, -1);
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	if (tState.aErrands[EP_HEALER].nErrand == ER_DEMON && !tState.aErrands[EP_HEALER].nStep) {
		DarkeningHouseSet(SeedOf(pEvent), pEvent->nDifficulty, tState.aErrands[EP_HEALER].aPick[0]);
		ErrandHouses().insert(SeedOf(pEvent));
	}
	if (tState.aErrands[EP_TAVERN].nErrand == ER_BOUNTY)
		DarkeningBountySet(SeedOf(pEvent), pEvent->nDifficulty, tState.aErrands[EP_TAVERN].aPick[0]);
	else if (tState.aErrands[EP_TAVERN].nErrand == ER_TRAVELLER && tState.aErrands[EP_TAVERN].nStep)
		ErrandBalrog(pEvent);
}
static bool ErrandBareHands()
{
	IblisUserItem aItems[128];
	const int n = gpEngine->UserItems(aItems, 128);
	for (int i = 0; i < n && i < 128; i++)
		if (aItems[i].nPlace == 0 && (aItems[i].nBodyLocation == 4 || aItems[i].nBodyLocation == 5))   /* bodylocs.txt rarm, larm */
			for (const ErrandThing &r : Errands().aThings)
				if (r.cKind == 'b' && r.cPart == 'w' && !_stricmp(r.sCode.c_str(), aItems[i].szCode))
					return false;
	return true;
}
/* a level entered; a monster dead by the player: Gillian's bursts, some carry reagents while they are wanted, Ogden's leaves its horn */
void ErrandEvent(const IblisQuestEvent *pEvent)
{
	if (Errands().aIn.empty())
		return;
	const int nDungeon = DarkeningDungeonLevelOf(pEvent->nLevelId);
	QuestState tState;
	if ((pEvent->nEvent == IBLIS_QUEST_ENTER || (pEvent->nEvent == IBLIS_QUEST_PICKUP && pEvent->szItem && !_stricmp(pEvent->szItem, kEyepiece)))
	    && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		ErrandTomeOpens(pEvent, tState);
	if (pEvent->nEvent == IBLIS_QUEST_ENTER) {
		if (nDungeon > 0 && !DarkeningIsSetPlace(pEvent->nLevelId)) {   /* a quest's own place is not the dungeon level it is played as */
			ErrandEntered()[SeedOf(pEvent)].insert(nDungeon);
			if (ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
				ErrandLay(pEvent, tState, nDungeon);
		}
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_OBJECT) {
		if (nDungeon > 0 && pEvent->szObject && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			ErrandUse(pEvent, tState);
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_PICKUP) {
		if (pEvent->szItem && !_stricmp(pEvent->szItem, kKey) && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aErrands[EP_TAVERN].nErrand == ER_CHEST
		    && !tState.aErrands[EP_TAVERN].nStep) {
			ErrandLogLine(EP_TAVERN, tState.aErrands[EP_TAVERN], false);
			tState.aErrands[EP_TAVERN].nStep = 1;
			WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
			SendLog(tState);
		}
		return;
	}
	if (pEvent->nEvent == IBLIS_QUEST_KILL && pEvent->nLevelId == ErrandHouseLevel()) {
		if (!pEvent->szMonster || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aErrands[EP_HEALER].nErrand != ER_DEMON || tState.aErrands[EP_HEALER].nStep)
			return;
		const char *szDemon = DarkeningHouseRow(tState.aErrands[EP_HEALER].aPick[0]);
		if (szDemon && !_stricmp(szDemon, pEvent->szMonster)) {
			ErrandLogLine(EP_HEALER, tState.aErrands[EP_HEALER], false);
			tState.aErrands[EP_HEALER].nStep = 1;
			WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
			SendLog(tState);
			gpEngine->QuestSoundLater("darkening:questdon", 10);
			gpEngine->Log("quests: the demon in the villager's house is dead");
		}
		return;
	}
	if (nDungeon < 1 || !pEvent->szMonster || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return;
	const Errand &tPepin = tState.aErrands[EP_HEALER], &tAdria = tState.aErrands[EP_WITCH], &tOgden = tState.aErrands[EP_TAVERN];
	const int nWanted = (tPepin.nErrand == ER_REAGENTS ? tPepin.aPick[0] : 0) + (tAdria.nErrand == ER_POTIONS ? tAdria.aPick[0] : 0);
	if (nWanted && ErrandRoll(12) == 0 && gpEngine->QuestPlayerItem(kReagents, 0) < nWanted)
		ErrandPlain(pEvent, kReagents, 0);
	const char *szName;
	int nLevel;
	if (tOgden.nErrand == ER_BOUNTY && gpEngine->QuestPlayerItem(kHorn, 0) < 1)
		if (const char *szRow = DarkeningBountyRow(tOgden.aPick[0], &szName, &nLevel))
			if (!_stricmp(szRow, pEvent->szMonster)) {
				ErrandPlain(pEvent, kHorn, 0);
				gpEngine->QuestSoundLater("darkening:questdon", 10);
				gpEngine->Log("quests: Ogden's creature is dead, and its horn lies there");
			}
	bool bWorn = false;
	if (tOgden.nErrand == ER_TRAVELLER && tOgden.nStep) {   /* "it tasted the blood of a very specific kind of creature": a Balrog's */
		const int nType = DarkeningMonsterTypeOf(pEvent->szMonster);
		const unsigned int nAxe = nType >= MT_BALROG_FIRST && nType <= MT_BALROG_LAST ? ErrandUnique("The Traveller's Axe", &bWorn) : 0;
		if (nAxe && bWorn && gpEngine->UserItemBecome(nAxe, "e86", 53, "Bloodsworn Axe")) {
			gpEngine->QuestSoundLater("darkening:questdon", 10);
			gpEngine->UserMessageText("The axe has tasted its blood");
			ErrandEnd(pEvent, tState, EP_TAVERN, "done");
			return;
		}
	}
	Errand &tDream = tState.aErrands[EP_BMAID];
	const ErrandThing *pFamily = tDream.nErrand == ER_DREAM && !tDream.nStep ? ErrandWants(tDream, 0) : 0;
	if (pFamily && ErrandIsFamily(*pFamily, DarkeningMonsterTypeOf(pEvent->szMonster)) && ErrandBareHands()) {
		tDream.nStep = 1;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1, nDeepest = ErrandDeepest(pEvent);
		gpEngine->QuestMissile("d1_hive_exp", nX, nY);
		for (int i = -1; i <= 1; i++) {
			ErrandItemDrop(pEvent, i ? IBLIS_QUALITY_MAGIC : IBLIS_QUALITY_RARE, nDeepest, i);
			IblisMonsterDrop tGold = {};
			tGold.nSize = sizeof(tGold);
			tGold.nDifficulty = pEvent->nDifficulty;
			tGold.nGold = (10 + ErrandRoll(11)) * DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel);
			gpEngine->QuestDrop(&tGold, nX + i, nY - 1);
		}
		gpEngine->Log("quests: Gillian's grandmother dreamt true");
	}
}
/* the first talk of a visit to town: whether the person asks a favour, one visit in three when none of theirs is open; true when it was asked */
bool ErrandAsked(const IblisQuestEvent *pEvent, const Store &st)
{
	const int nWho = Errands().aIn.empty() ? -1 : ErrandPerson(st.szType);
	Talk &t = TalkOf(pEvent->nPlayerId);
	if (nWho < 0 || (t.nErrandAsked & (1 << nWho)) || !HasStoreBox() || gpEngine->nSize < (int)(offsetof(IblisEngine, UserItemBecome) + sizeof(void *)))
		return false;
	QuestState tState;
	if (nWho == EP_BMAID && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aErrands[nWho].nErrand == ER_DREAM && tState.aErrands[nWho].nStep) {
		ErrandEnd(pEvent, tState, nWho, "done");
		CutLine("darkening:bmaid30");
		t.nErrandAsked |= 1 << nWho;
		return true;
	}
	if (nWho == EP_TAVERN && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aErrands[nWho].nErrand == ER_CHEST && tState.aErrands[nWho].nStep == 1
	    && gpEngine->QuestPlayerItem(kKey, 0) > 0) {   /* "I see that you have found the key", once */
		tState.aErrands[nWho].nStep = 2;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		CutLine("darkening:tavown35");
		t.nErrandAsked |= 1 << nWho;
		return true;
	}
	if (nWho == EP_TAVERN && ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) && tState.aErrands[nWho].nErrand == ER_TRAVELLER && tState.aErrands[nWho].nStep == 1
	    && ErrandUnique("The Traveller's Axe", 0)) {   /* "Yes, that is certainly the weapon that he wore", once */
		ErrandLogLine(nWho, tState.aErrands[nWho], false);
		tState.aErrands[nWho].nStep = 2;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		SendLog(tState);
		CutLine("darkening:tavown28");
		t.nErrandAsked |= 1 << nWho;
		return true;
	}
	t.nErrandAsked |= 1 << nWho;
	const int nDeepest = ErrandDeepest(pEvent);
	if (nDeepest < 2 || !ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState) || tState.aErrands[nWho].nErrand || ErrandRoll(3))
		return false;
	std::vector<const ErrandInfo *> aCan;
	const int nHad = tState.aCut[CQ_ERRANDS].nVar1;
	const auto Can = [&](const ErrandInfo &e) {   /* the two that give a skill point, once a difficulty */
		return e.nWho == nWho && Errands().aIn.count(e.nErrand) && !(e.nErrand == ER_SCROLLS && (nHad & EF_TAUGHT)) && !(e.nErrand == ER_BOOK && (nHad & EF_TOME))
		    && !(e.nErrand == ER_DEMON && (ErrandHouseLevel() <= 0 || ErrandHouses().count(SeedOf(pEvent))));   /* and the house, once a game */
	};
	for (const ErrandInfo &e : kErrands)   /* another than the last, where there is one */
		if (Can(e) && e.nErrand != tState.aErrands[nWho].nLast)
			aCan.push_back(&e);
	if (aCan.empty())   /* one with a single errand asks it again */
		for (const ErrandInfo &e : kErrands)
			if (Can(e))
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
	const int nWant = e.nErrand == ER_CARAVAN ? 3 : e.nErrand == ER_BOOK ? 3 : e.nErrand == ER_LIST ? 3 + ErrandRoll(3)
	    : e.nErrand == ER_SALE || e.nErrand == ER_REAGENTS || e.nErrand == ER_POTIONS || e.nErrand == ER_BOUNTY || e.nErrand == ER_FIGURINE || e.nErrand == ER_CLEARWATER
	            || e.nErrand == ER_CHEST || e.nErrand == ER_TRAVELLER || e.nErrand == ER_DEVICE || e.nErrand == ER_DEMON ? 0 : 1;
	if (e.nErrand == ER_FIGURINE || e.nErrand == ER_CLEARWATER || e.nErrand == ER_CHEST) {
		e.aPick[1] = (unsigned short)ErrandLevel(nDeepest, 0);
		e.aPick[2] = (unsigned short)ErrandLevel(nDeepest, e.aPick[1]);
		std::set<int> &tLaid = ErrandLaid()[SeedOf(pEvent)];   /* asked again in one game: laid again */
		tLaid.erase(e.nErrand * 32 + e.aPick[1]);
		if (e.nErrand == ER_CHEST) {
			tLaid.erase(31 * 32 + e.aPick[2]);
			ErrandChests().erase(SeedOf(pEvent));
		}
		const char *const kLeft = e.nErrand == ER_FIGURINE ? kFigurine : e.nErrand == ER_CHEST ? kKey : 0;
		while (kLeft && gpEngine->QuestPlayerItem(kLeft, 0) > 0 && gpEngine->QuestPlayerItem(kLeft, 1) > 0)   /* one left of an errand given up */
			;
		if (e.nErrand == ER_CLEARWATER)
			ErrandFlasks(pEvent, kFlask, ERRAND_FLASKS - gpEngine->QuestPlayerItem(kFlask, 0) - gpEngine->QuestPlayerItem(kClearwater, 0));
	}
	if (e.nErrand == ER_DEMON) {
		const int u = DarkeningHousePick(nDeepest, (unsigned int)ErrandRoll(1000));
		if (u < 0)
			return false;
		e.aPick[0] = (unsigned short)u;
		DarkeningHouseSet(SeedOf(pEvent), pEvent->nDifficulty, u);
		ErrandHouses().insert(SeedOf(pEvent));
	}
	if (e.nErrand == ER_TRAVELLER || e.nErrand == ER_DEVICE) {   /* he "ventured too close to the cathedral": its four levels */
		e.aPick[1] = (unsigned short)(e.nErrand == ER_DEVICE ? ErrandLevel(nDeepest, 0) : 1 + ErrandRoll(nDeepest > 3 ? 4 : nDeepest + 1));
		ErrandLaid()[SeedOf(pEvent)].erase(e.nErrand * 32 + e.aPick[1]);
	}
	const char *const kOld[2] = { e.nErrand == ER_DEVICE ? kDevice : e.nErrand == ER_BOOK ? kTomeShut : 0, e.nErrand == ER_BOOK ? kEyepiece : 0 };
	for (const char *szOld : kOld)   /* left of one given up */
		while (szOld && gpEngine->QuestPlayerItem(szOld, 0) > 0 && gpEngine->QuestPlayerItem(szOld, 1) > 0)
			;
	if (e.nErrand == ER_REAGENTS || e.nErrand == ER_POTIONS)
		e.aPick[0] = (unsigned short)(3 + ErrandRoll(3));
	if (e.nErrand == ER_BOUNTY) {
		const int u = ErrandBounty(pEvent, nDeepest);
		if (u < 0)
			return false;
		e.aPick[0] = (unsigned short)u;
		while (gpEngine->QuestPlayerItem(kHorn, 0) > 0 && gpEngine->QuestPlayerItem(kHorn, 1) > 0)   /* another creature's is no proof */
			;
	}
	for (int i = 0; i < nWant; i++)
		if (!ErrandDraw(e, e.nErrand == ER_ENCHANT ? 'a' : e.nErrand == ER_DREAM ? 'f' : e.nErrand == ER_SCROLLS || ((e.nErrand == ER_LIST || e.nErrand == ER_BOOK) && i + 1 < nWant) ? 'm' : 'b', nLevel, nDeepest))
			return false;
	if (e.nErrand == ER_SCROLLS)
		e.aPick[1] = (unsigned short)(3 + ErrandRoll(3));
	tState.aErrands[nWho] = e;
	WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
	SendLog(tState);
	ErrandHouse(tState);
	CutLine(tInfo.szStart);
	std::string s = std::string("quests: ") + pEvent->szPlayerName + " asked an errand: " + tInfo.szTitle;
	for (int i = 0; i < e.nCount; i++)
		if (const ErrandThing *p = ErrandWants(e, i))
			s += (i ? ", " : ": ") + p->sName;
	const char *szName;
	int nTheirs;
	if (e.nErrand == ER_BOUNTY && DarkeningBountyRow(e.aPick[0], &szName, &nTheirs))
		s += std::string(": ") + szName + ", level " + std::to_string(nTheirs);
	gpEngine->Log(s.c_str());
	return true;
}
