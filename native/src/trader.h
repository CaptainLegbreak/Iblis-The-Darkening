/* The Wandering Trader (a cut quest, The Darkening 2's; rules/darkening/cut_quests.json Q_TRADER: docs/CUT_QUESTS.md): Hellfire's pedlar, whose pictures, number and
 * empty text are in its files and whose code never was. When the player comes back to town from a dungeon level deeper than any he had entered in the difficulty, he comes
 * too, walking the town's paths (the one townsperson who does: TraderMind), and asks for one plain thing: a helm, a shield or a sword. For it he gives a magic one of its
 * kind, made as an errand's reward is, of the depth the player has seen and on no lesser a base than the plain one's, and goes. He goes too when the player next goes down.
 *
 * Kept for each character and difficulty in aCut[CQ_TRADER]: nVar1 the deepest of levels 1 to 16 entered, bLog of 17 to 24, nVar2 0 nothing, 1 he is to come, 2 to 4 he is here
 * and wants a helm, a shield or a sword. What he is doing in a game is by its seed.
 *
 * The pack's data/darkening/trader.txt (tools/trader.py) lists the helms, shields and swords: code, h s or w, level, the normal base's code, name. No file: no Trader.
 *
 * Part of darkening_quests.cpp, in its namespace. */
enum { MENU_TRADER = 201, TRADER_FIRST_ROW = 12, TRADER_MOST = 5 };
enum { TS_NONE = 0, TS_HERE, TS_LEAVING, TS_GONE };
static const char *const kTrader = "darkening:town_trader";
struct TraderWare {
	std::string sCode, sName;
	char cKind;
	int nLevel;
};
static const std::vector<TraderWare> &TraderWares()
{
	static std::vector<TraderWare> *pWares;
	if (pWares)
		return *pWares;
	pWares = new std::vector<TraderWare>;
	unsigned int nSize = 0;
	const char *pText = (const char *)gpEngine->ReadFile("data\\darkening\\trader.txt", &nSize);
	const std::string sAll(pText ? pText : "", pText ? nSize : 0);
	for (size_t nAt = 0; nAt < sAll.size();) {
		size_t nEnd = sAll.find('\n', nAt);
		if (nEnd == std::string::npos)
			nEnd = sAll.size();
		std::string s = sAll.substr(nAt, nEnd - nAt);
		nAt = nEnd + 1;
		while (!s.empty() && s[s.size() - 1] == '\r')
			s.erase(s.size() - 1);
		const size_t a = s.find('\t'), b = a == std::string::npos ? a : s.find('\t', a + 1), c = b == std::string::npos ? b : s.find('\t', b + 1), d = c == std::string::npos ? c : s.find('\t', c + 1);
		if (d == std::string::npos)
			continue;
		TraderWare t;
		t.sCode = s.substr(0, a);
		t.cKind = s[a + 1];
		t.nLevel = atoi(s.c_str() + b + 1);
		t.sName = s.substr(d + 1);
		if (DarkeningBaseDrops(s.substr(c + 1, d - c - 1).c_str()))   /* not the bases that only uniques have */
			pWares->push_back(t);
	}
	return *pWares;
}
static const TraderWare *TraderWareOf(const char *szCode)
{
	for (const TraderWare &t : TraderWares())
		if (szCode && !_stricmp(t.sCode.c_str(), szCode))
			return &t;
	return 0;
}
static const struct TraderKind {
	char cKind;
	const char *szName, *aszLines[2];   /* his ditty: the words are ours, as Hellfire shipped none */
} kTraderKinds[3] = {
	{ 'h', "helm", { "A helm, a helm, as plain as can be,", "and a better one you shall have from me!" } },
	{ 's', "shield", { "A shield, a shield, with never a charm,", "and I'll hang a finer upon your arm!" } },
	{ 'w', "sword", { "A sword, a sword, but a common blade,", "and you'll not regret the trade we made!" } },
};
struct TraderGame {
	int nStage;
	DWORD dwHold;   /* he stands and talks until then */
	int anWay[3], nStuck, nLastX, nLastY;   /* TraderMind's */
	int bWatch, nWatchX, nWatchY;   /* the squares about this one are watched for the player's step (TraderWatch) */
};
static std::map<unsigned int, TraderGame> &TraderGames()
{
	static std::map<unsigned int, TraderGame> tGames;
	return tGames;
}
static bool TraderOn()
{
	return !TraderWares().empty() && HellfireOn();
}
/* the paths he keeps to, in Old Tristram's squares, by the town's own solid ones: down from the cathedral and about the well; and which points lie next to which, the way
 * between them straight and clear */
static const int kTraderPath[][2] = {
	{ 28, 33 }, { 25, 39 }, { 26, 45 }, { 27, 46 }, { 32, 46 }, { 36, 50 }, { 38, 50 }, { 45, 48 }, { 52, 48 }, { 53, 48 }, { 54, 49 }, { 58, 56 }, { 58, 63 },
	{ 58, 66 }, { 65, 67 }, { 66, 68 }, { 64, 74 }, { 64, 75 }, { 65, 76 }, { 66, 76 }, { 60, 75 }, { 57, 70 }, { 57, 69 }, { 56, 68 }, { 49, 69 }, { 46, 72 },
	{ 53, 66 }, { 73, 74 }, { 76, 74 }, { 58, 73 }
};
static const int kTraderWays[][2] = {
	{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 }, { 5, 6 }, { 6, 7 }, { 7, 8 }, { 8, 9 }, { 9, 10 }, { 10, 11 }, { 11, 12 }, { 12, 13 }, { 13, 14 }, { 14, 15 },
	{ 15, 16 }, { 16, 17 }, { 17, 18 }, { 18, 19 }, { 19, 20 }, { 20, 21 }, { 21, 22 }, { 22, 23 }, { 23, 24 }, { 24, 25 }, { 25, 26 }, { 13, 26 }, { 19, 27 },
	{ 27, 28 }, { 13, 29 }, { 20, 29 }
};
enum { TRADER_PATHS = sizeof(kTraderPath) / sizeof(kTraderPath[0]), TRADER_WAYS = sizeof(kTraderWays) / sizeof(kTraderWays[0]) };
/* the point next to nFrom on the shortest way to nTo */
static int TraderNext(int nFrom, int nTo)
{
	int anNext[TRADER_PATHS], anQueue[TRADER_PATHS], nHead = 0, nTail = 0;
	memset(anNext, -1, sizeof(anNext));
	anNext[nTo] = nTo;
	anQueue[nTail++] = nTo;
	while (nHead < nTail && anNext[nFrom] < 0) {   /* from the end back: each point's next is the one it was found from */
		const int n = anQueue[nHead++];
		for (int i = 0; i < TRADER_WAYS; i++) {
			const int m = kTraderWays[i][0] == n ? kTraderWays[i][1] : kTraderWays[i][1] == n ? kTraderWays[i][0] : -1;
			if (m >= 0 && anNext[m] < 0) {
				anNext[m] = n;
				anQueue[nTail++] = m;
			}
		}
	}
	return anNext[nFrom] < 0 ? nFrom : anNext[nFrom];
}
static int TraderPointAt(int nX, int nY)
{
	int nBest = 0, nFar = 1 << 30;
	for (int i = 0; i < TRADER_PATHS; i++) {
		const int nDx = kTraderPath[i][0] - nX, nDy = kTraderPath[i][1] - nY;
		if (nDx * nDx + nDy * nDy < nFar) {
			nFar = nDx * nDx + nDy * nDy;
			nBest = i;
		}
	}
	return nBest;
}
/* whether a square is out of the player's sight on a screen of 1024 by 768, his own in the middle */
static bool TraderUnseen(int nDx, int nDy)
{
	return abs(nDx - nDy) > 14 || abs(nDx + nDy) > 22;
}

/* his mind (monster.ai "dktrader") */
static void TraderMind(const IblisMonster *pMonster)
{
	TraderGame &tGame = TraderGames()[pMonster->nSeed];
	int *const pMemory = tGame.anWay;   /* (his own pMemory is Diablo II's when somebody talks with him) 0 the point he walks to, from 1; 1 thinks spent on the way to it; 2 the point he is bound for, from 1 */
	const int nX = (pMonster->nX - pMonster->nOriginX) >> 1, nY = (pMonster->nY - pMonster->nOriginY) >> 1;
	const bool bEnemy = pMonster->nSize >= (int)sizeof(IblisMonster) && pMonster->nEnemyId;
	const int nDx = nX - ((pMonster->nEnemyX - pMonster->nOriginX) >> 1), nDy = nY - ((pMonster->nEnemyY - pMonster->nOriginY) >> 1);
	if (tGame.nStage == TS_LEAVING && (!bEnemy || TraderUnseen(nDx, nDy)))
		tGame.nStage = TS_GONE;
	if (tGame.nStage == TS_GONE || tGame.nStage == TS_NONE) {   /* out of town: unseen until the player goes down, when he is taken from the game */
		gpEngine->AiState("invis", 1);
		gpEngine->AiIdle(100);
		return;
	}
	if (tGame.nStage == TS_HERE && tGame.dwHold && (int)(tGame.dwHold - GetTickCount()) > 0) {
		gpEngine->AiIdle(10);
		return;
	}
	const bool bHidden = bEnemy && TraderUnseen(nDx, nDy);
	int &nStuck = tGame.nStuck;   /* thinks on the way that found him where he was */
	nStuck = pMemory[0] && tGame.nLastX == pMonster->nX && tGame.nLastY == pMonster->nY ? nStuck + 1 : 0;
	tGame.nLastX = pMonster->nX;
	tGame.nLastY = pMonster->nY;
	if (pMemory[0]) {
		const int nAt = pMemory[0] - 1;
		if ((abs(kTraderPath[nAt][0] - nX) <= 1 && abs(kTraderPath[nAt][1] - nY) <= 1) || ++pMemory[1] > 40) {
			pMemory[1] = 0;
			if (nAt == pMemory[2] - 1) {
				pMemory[2] = 0;
				pMemory[0] = 0;
				if (tGame.nStage == TS_HERE && !bHidden) {   /* there: he rests where he is seen */
					gpEngine->AiIdle(75 + gpEngine->AiRandom(175));
					return;
				}
			} else {
				pMemory[0] = 1 + TraderNext(nAt, pMemory[2] - 1);
			}
		}
	}
	if (!pMemory[0]) {   /* where to: from the player as he leaves; to one who is out of his sight; else anywhere near */
		const int nAt = TraderPointAt(nX, nY), nMeX = nX - nDx, nMeY = nY - nDy;
		int nTo = nAt, nBest = -1;
		for (int i = 0; i < TRADER_PATHS; i++) {
			const int ax = abs(kTraderPath[i][0] - nMeX), ay = abs(kTraderPath[i][1] - nMeY), nFar = ax > ay ? ax : ay;
			int nWorth = gpEngine->AiRandom(100);
			if (i == nAt || abs(kTraderPath[i][0] - nX) + abs(kTraderPath[i][1] - nY) < 4)
				continue;
			if (tGame.nStage == TS_LEAVING)
				nWorth = nFar * 100;
			else if (bEnemy && (nFar < 3 || nFar > 9))   /* not into him, nor far from him */
				nWorth = nFar < 3 ? 0 : 100 - (nFar > 100 ? 100 : nFar);
			else
				nWorth += 100;
			if (nWorth > nBest) {
				nBest = nWorth;
				nTo = i;
			}
		}
		pMemory[2] = 1 + nTo;
		pMemory[0] = 1 + (abs(kTraderPath[nAt][0] - nX) <= 1 && abs(kTraderPath[nAt][1] - nY) <= 1 ? TraderNext(nAt, nTo) : nAt);
		pMemory[1] = 0;
	}
	const int *p = kTraderPath[pMemory[0] - 1];
	if (nStuck < 2 && gpEngine->AiWalkTo(pMonster->nOriginX + 2 * p[0] + 1, pMonster->nOriginY + 2 * p[1] + 1, 0))
		return;
	for (int i = 0, n = gpEngine->AiRandom(8); i < 8; i++) {   /* somebody in his way: a few steps aside, then on */
		static const int kSide[8][2] = { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } };
		const int *const k = kSide[(n + i) & 7];
		if (gpEngine->AiWalkTo(pMonster->nX + 4 * k[0], pMonster->nY + 4 * k[1], 0))
			return;
	}
	gpEngine->AiIdle(15);
}

/* the plain things of the kind he wants that the player carries */
static std::vector<std::pair<IblisUserItem, const TraderWare *>> TraderChoices(char cKind)
{
	std::vector<std::pair<IblisUserItem, const TraderWare *>> aOut;
	IblisUserItem aItems[128];
	const int n = gpEngine->UserItems(aItems, 128);
	for (int i = 0; i < n && i < 128 && aOut.size() < TRADER_MOST; i++) {
		const TraderWare *p = aItems[i].nPlace == 1 && aItems[i].nQuality < IBLIS_QUALITY_MAGIC ? TraderWareOf(aItems[i].szCode) : 0;
		if (p && p->cKind == cKind)
			aOut.push_back(std::make_pair(aItems[i], p));
	}
	return aOut;
}
static void TraderRow(int nRow, const std::string &s, int nFlags)
{
	gpEngine->QuestMenuText(nRow, s.substr(0, 95).c_str(), 0, C | nFlags, -1);
}
static void TraderShow(const Quest &q, const char *szNote = 0)
{
	TraderRow(2, "The Wandering Trader", GOLD);
	gpEngine->QuestMenuLine(5, 0, 0, IBLIS_MENU_LINE, -1);
	if (q.nVar2 < 2) {
		TraderRow(8, szNote ? szNote : "He has nothing to ask of you today", 0);
	} else {
		const TraderKind &t = kTraderKinds[(q.nVar2 - 2) % 3];
		TraderRow(7, t.aszLines[0], GOLD);
		TraderRow(9, t.aszLines[1], GOLD);
		const auto aChoices = TraderChoices(t.cKind);
		if (aChoices.empty() || szNote)
			TraderRow(TRADER_FIRST_ROW, szNote ? szNote : (std::string("You carry no plain ") + t.szName).c_str(), szNote ? IBLIS_MENU_RED : 0);
		else
			for (size_t i = 0; i < aChoices.size(); i++)
				TraderRow(TRADER_FIRST_ROW + (aChoices.size() > 4 ? (int)i : 2 * (int)i), "Give him the " + aChoices[i].second->sName, S | BLUE);
	}
	gpEngine->QuestMenuLine(22, "darkening:ui:stores.S_StartTalk.6", 0, C | S, -1);
	gpEngine->QuestMenuShow(MENU_TRADER, 1, -1);
}

/* a magic thing of the kind, of the depth the player has seen; none lesser than the plain one's base where one turns up */
static bool TraderGives(const IblisQuestEvent *pEvent, const TraderWare &tPlain)
{
	const int nDeepest = ErrandDeepest(pEvent), nLevel = DarkeningAreaLevel(nDeepest, pEvent->nDifficulty, pEvent->nPlayerLevel) + 4;
	const unsigned int nSeed = GetTickCount() * 2654435761u ^ (unsigned int)time(NULL) ^ pEvent->nPlayerId;
	IblisMonsterDrop tBest = {};
	std::string sItem, sPrefix, sSuffix;   /* the next one made takes the last one's names' place */
	int nBest = -1;
	DarkeningDropFor(pEvent->nPlayerId);
	for (int i = 0; i < 600 && nBest < tPlain.nLevel; i++) {
		IblisMonsterDrop tDrop;
		if (!DarkeningErrandItem(&tDrop, nLevel, nDeepest, pEvent->nDifficulty, IBLIS_QUALITY_MAGIC, nSeed + 7919u * i))
			continue;
		const TraderWare *p = TraderWareOf(tDrop.szItem);
		if (p && p->cKind == tPlain.cKind && p->nLevel > nBest) {
			tBest = tDrop;
			sItem = tDrop.szItem;
			sPrefix = tDrop.szPrefix ? tDrop.szPrefix : "";
			sSuffix = tDrop.szSuffix ? tDrop.szSuffix : "";
			nBest = p->nLevel;
		}
	}
	DarkeningDropFor(0);
	if (nBest < 0)
		return false;
	tBest.szItem = sItem.c_str();
	tBest.szPrefix = sPrefix.empty() ? 0 : sPrefix.c_str();
	tBest.szSuffix = sSuffix.empty() ? 0 : sSuffix.c_str();
	const TraderWare *p = TraderWareOf(nBest < tPlain.nLevel ? tPlain.sCode.c_str() : tBest.szItem);
	IblisGiveItem tGive;
	memset(&tGive, 0, sizeof(tGive));
	tGive.nSize = sizeof(tGive);
	tGive.szItem = nBest < tPlain.nLevel ? tPlain.sCode.c_str() : tBest.szItem;   /* deeper things than he can find: his magic on the plain one's own base */
	tGive.nItemLevel = tBest.nItemLevel;
	tGive.nQuality = IBLIS_QUALITY_MAGIC;
	tGive.szPrefix = tBest.szPrefix;
	tGive.szSuffix = tBest.szSuffix;
	tGive.bIdentified = 1;
	if (!gpEngine->QuestGiveItem(&tGive)) {   /* no room: at his feet */
		tBest.szItem = tGive.szItem;
		if (!gpEngine->QuestDrop(&tBest, (pEvent->nX - pEvent->nOriginX) >> 1, ((pEvent->nY - pEvent->nOriginY) >> 1) + 1))
			return false;
	}
	char szLine[200];
	snprintf(szLine, sizeof(szLine), "quests: the Wandering Trader gives %s a %s (%s, level %d; %s, %s) for a %s", pEvent->szPlayerName, p ? p->sName.c_str() : "", tGive.szItem,
	    tGive.nItemLevel, tGive.szPrefix ? tGive.szPrefix : "-", tGive.szSuffix ? tGive.szSuffix : "-", tPlain.sName.c_str());
	gpEngine->Log(szLine);
	return true;
}

/* the town's rooms are not all in play as the player comes in, so he can't be made out of sight then: the ring of squares three from the player is watched, and he comes
 * as the player's walk crosses it (IBLIS_QUEST_STEP) */
static void TraderWatch(const IblisQuestEvent *pEvent, TraderGame &tGame, bool bOn)
{
	if (tGame.bWatch) {
		tGame.bWatch = 0;
		for (int x = -3; x <= 3; x++)
			for (int y = -3; y <= 3; y++)
				if (abs(x) == 3 || abs(y) == 3)
					gpEngine->QuestWatch(pEvent->nLevelId, tGame.nWatchX + x, tGame.nWatchY + y, 0);
	}
	if (!bOn)
		return;
	tGame.bWatch = 1;
	tGame.nWatchX = (pEvent->nX - pEvent->nOriginX) >> 1;
	tGame.nWatchY = (pEvent->nY - pEvent->nOriginY) >> 1;
	for (int x = -3; x <= 3; x++)
		for (int y = -3; y <= 3; y++)
			if (abs(x) == 3 || abs(y) == 3)
				gpEngine->QuestWatch(pEvent->nLevelId, tGame.nWatchX + x, tGame.nWatchY + y, 1);
}

/* he comes: on one of his paths' points that the player doesn't see and is near enough to, the nearest */
static void TraderComes(const IblisQuestEvent *pEvent, Quest &q)
{
	TraderGame &tGame = TraderGames()[SeedOf(pEvent)];
	if (tGame.nStage == TS_HERE)
		return;
	const int nX = (pEvent->nX - pEvent->nOriginX) >> 1, nY = (pEvent->nY - pEvent->nOriginY) >> 1;
	std::vector<std::pair<int, int>> aNear;
	for (int i = 0; i < TRADER_PATHS; i++) {
		const int nDx = kTraderPath[i][0] - nX, nDy = kTraderPath[i][1] - nY, nFar = abs(nDx) > abs(nDy) ? abs(nDx) : abs(nDy);
		if (TraderUnseen(nDx, nDy) && nFar <= 30)
			aNear.push_back(std::make_pair(nFar, i));
	}
	std::sort(aNear.begin(), aNear.end());
	const int nTown = pEvent->nLevelId;
	if (tGame.nStage)   /* the one of his last visit went for the game */
		gpEngine->QuestMonsterSwap(nTown, kTrader, kTrader);
	int nAt = -1;
	for (size_t i = 0; i < aNear.size() && nAt < 0; i++)   /* a room the engine has open: the player's or one beside it */
		if (gpEngine->QuestSpawnMonster(kTrader, kTraderPath[aNear[i].second][0], kTraderPath[aNear[i].second][1]))
			nAt = aNear[i].second;
	TraderWatch(pEvent, tGame, nAt < 0);
	if (nAt < 0)
		return;
	tGame.nStage = TS_HERE;
	memset(tGame.anWay, 0, sizeof(tGame.anWay));
	tGame.dwHold = 0;
	if (q.nVar2 < 2)
		q.nVar2 = (unsigned char)(2 + ErrandRoll(3));
	char szLine[160];
	snprintf(szLine, sizeof(szLine), "quests: the Wandering Trader comes to %s at %d,%d, for a %s", pEvent->szPlayerName, kTraderPath[nAt][0], kTraderPath[nAt][1], kTraderKinds[(q.nVar2 - 2) % 3].szName);
	gpEngine->Log(szLine);
}
void TraderNewGame(unsigned int nSeed)
{
	TraderGames().erase(nSeed);
}
/* true when the event was his */
static bool TraderEvent(const IblisQuestEvent *pEvent)
{
	if (!pEvent->nPlayerId || !TraderOn())
		return false;
	const int nTown = gpEngine->LevelIdByName("Darkening - Old Tristram"), nDungeon = DarkeningDungeonLevelOf(pEvent->nLevelId);
	QuestState tState;
	const bool bTalk = pEvent->nEvent == IBLIS_QUEST_TALK && !_stricmp(pEvent->szMonster ? pEvent->szMonster : "", kTrader);
	const bool bMenu = pEvent->nEvent == IBLIS_QUEST_MENU && pEvent->nUnitId == MENU_TRADER;
	if (pEvent->nEvent == IBLIS_QUEST_ENTER && nDungeon > 0 && !DarkeningIsSetPlace(pEvent->nLevelId)) {
		if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
			return false;
		Quest &q = tState.aCut[CQ_TRADER];
		const Quest tWas = q;
		unsigned char &nDeepest = nDungeon > 16 ? q.bLog : q.nVar1;
		if (q.nVar2 > 1)
			q.nVar2 = 0;   /* he doesn't wait */
		if (nDungeon > nDeepest) {
			nDeepest = (unsigned char)nDungeon;
			q.nVar2 = 1;
		}
		if (memcmp(&q, &tWas, sizeof(q)))
			WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		TraderGame &tGame = TraderGames()[SeedOf(pEvent)];
		if (tGame.nStage) {
			tGame.nStage = TS_GONE;
			gpEngine->QuestMonsterRemove(nTown, kTrader);
		}
		return false;
	}
	if (!bTalk && !bMenu && (gpEngine->nSize < (int)(offsetof(IblisEngine, QuestWatch) + sizeof(void *)) || pEvent->nLevelId != nTown || (pEvent->nEvent != IBLIS_QUEST_ENTER && pEvent->nEvent != IBLIS_QUEST_JOIN && pEvent->nEvent != IBLIS_QUEST_MINUTE && pEvent->nEvent != IBLIS_QUEST_STEP)))
		return false;
	if (!ReadState(pEvent->nPlayerId, pEvent->nDifficulty, tState))
		return false;
	Quest &q = tState.aCut[CQ_TRADER];
	TraderGame &tGame = TraderGames()[SeedOf(pEvent)];
	if (!bTalk && !bMenu) {
		if (tGame.nStage == TS_GONE && pEvent->nEvent == IBLIS_QUEST_MINUTE)
			gpEngine->QuestMonsterRemove(nTown, kTrader);
		if (q.nVar2 && tGame.nStage != TS_HERE) {
			TraderComes(pEvent, q);
			WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		}
		return pEvent->nEvent == IBLIS_QUEST_STEP;
	}
	if (bTalk) {
		gpEngine->QuestTalkTaken();
		if (tGame.nStage == TS_HERE)
			tGame.dwHold = GetTickCount() + 60000;
		TraderShow(q);
		return true;
	}
	const auto aChoices = q.nVar2 < 2 ? std::vector<std::pair<IblisUserItem, const TraderWare *>>() : TraderChoices(kTraderKinds[(q.nVar2 - 2) % 3].cKind);
	int nChoice = -1;
	for (int i = 0; i < (int)aChoices.size(); i++)
		if (pEvent->nExit == TRADER_FIRST_ROW + (aChoices.size() > 4 ? i : 2 * i))
			nChoice = i;
	if (nChoice >= 0) {
		if (!gpEngine->UserTargetItem(aChoices[nChoice].first.nItemId) || !gpEngine->SkillDestroyItem())
			return true;
		if (!TraderGives(pEvent, *aChoices[nChoice].second)) {   /* he has nothing: the plain one back */
			IblisGiveItem tBack;
			memset(&tBack, 0, sizeof(tBack));
			tBack.nSize = sizeof(tBack);
			tBack.szItem = aChoices[nChoice].second->sCode.c_str();
			tBack.nItemLevel = 1;
			tBack.nQuality = IBLIS_QUALITY_NORMAL;
			tBack.bIdentified = 1;
			gpEngine->QuestGiveItem(&tBack);
			TraderShow(q, "He has nothing to match it today");
			return true;
		}
		q.nVar2 = 0;
		WriteState(pEvent->nPlayerId, pEvent->nDifficulty, tState);
		gpEngine->QuestSoundLater("darkening:questdon", 1);
		if (tGame.nStage == TS_HERE)
			tGame.nStage = TS_LEAVING;
		memset(tGame.anWay, 0, sizeof(tGame.anWay));
	}
	tGame.dwHold = 0;
	gpEngine->QuestMenuClose();
	return true;
}
