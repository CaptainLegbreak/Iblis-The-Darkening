/* Checks the Darkening's generators against DevilutionX's level fixtures (its test/fixtures, Diablo I's and
 * Hellfire's layouts for given level seeds), as DevilutionX's own test/drlg_l*_test.cpp do: after the level is made,
 * every megatile of `dungeon` and every square's room index (dTransVal) must match. The cases come from
 * devx_cases.py; run_devx_fixtures.sh builds and runs it. Nothing of DevilutionX's is kept in this repository. */
#include "all.h"
#include "IblisModApi.h"
#include <string>
#include <vector>

extern "C" void DarkeningCreateLevel(int nLevel);
extern const IblisEngine *gpEngine;

struct Case {
	const char *szName, *szFixture;
	int nLevel;
	unsigned int nSeed;
	int bFullQuests, bOriginalCathedral, bHellfire;
	void (*pfnQuests)();
};
#include "cases.inc"

static std::string gsMod, gsFixtures;
static std::vector<std::string> gaKept;
static const void *Read(const char *szPath, unsigned int *pnSize)
{
	FILE *f = fopen((gsMod + szPath).c_str(), "rb");
	if (!f)
		return NULL;
	std::string s;
	char b[65536];
	size_t n;
	while ((n = fread(b, 1, sizeof(b), f)) > 0)
		s.append(b, n);
	fclose(f);
	gaKept.push_back(s);
	*pnSize = (unsigned int)s.size();
	return gaKept.back().data();
}
static void Log(const char *szLine) { }

int main(int argc, char **argv)
{
	if (argc < 3) {
		printf("devx_fixtures MOD_FOLDER\\ FIXTURES_FOLDER\\\n");
		return 2;
	}
	gaKept.reserve(4096);
	gsMod = argv[1];
	gsFixtures = argv[2];
	static IblisEngine tEngine = {};
	tEngine.nSize = sizeof(tEngine);
	tEngine.Log = Log;
	tEngine.ReadFile = Read;
	gpEngine = &tEngine;
#ifdef HELLFIRE
	const int bHellfireBuild = 1;
#else
	const int bHellfireBuild = 0;
#endif
	int nPassed = 0, nFailed = 0, nSkipped = 0;
	for (const Case &c : kCases) {
		/* this build is one of the two games: Hellfire's cases (hellfire, or Hellfire's own cathedral) or Diablo's */
		const int bHellfireCase = c.bHellfire || !c.bOriginalCathedral;
		if (bHellfireCase != bHellfireBuild) {
			++nSkipped;
			continue;
		}
		FILE *f = fopen((gsFixtures + c.szFixture).c_str(), "rb");
		if (!f) {
			printf("MISSING %s\n", c.szFixture);
			++nFailed;
			continue;
		}
		std::vector<unsigned short> aDun(2 + DMAXX * DMAXY * 13 + 4 * DMAXX * DMAXY);
		fread(aDun.data(), 2, aDun.size(), f);
		fclose(f);
		/* DevilutionX's TestInitGame and TestCreateDungeon */
		gbMaxPlayers = c.bFullQuests ? 1 : 4;
		memset(glSeedTbl, 0, sizeof(glSeedTbl));
		InitQuests();
		if (getenv("ALLQUESTS") && c.bFullQuests)   // InitQuests without the random quest pools
			for (int q = 0; q < MAXQUESTS; q++)
				quests[q]._qactive = QUEST_INIT;
		c.pfnQuests();
		glSeedTbl[c.nLevel] = c.nSeed;
		try {
			DarkeningCreateLevel(c.nLevel);
		} catch (...) {
			printf("FAIL  %s: the generator stopped\n", c.szName);
			++nFailed;
			continue;
		}
		int nBad = 0, nFirstX = -1, nFirstY = -1, nBadTrans = 0;
		for (int y = 0; y < DMAXY; y++)
			for (int x = 0; x < DMAXX; x++)
				if (dungeon[x][y] != (BYTE)aDun[2 + x + DMAXX * y] && nBad++ == 0)
					nFirstX = x, nFirstY = y;
		const unsigned short *pTrans = &aDun[2 + DMAXX * DMAXY * 13];
		for (int y = 16; y < 16 + DMAXY * 2; y++)
			for (int x = 16; x < 16 + DMAXX * 2; x++)
				if (dTransVal[x][y] != (BYTE)*pTrans++)
					nBadTrans++;
		if (getenv("DUMPDIR") && (nBad || nBadTrans)) {
			std::string sOut = std::string(getenv("DUMPDIR")) + "\\" + std::to_string(c.nLevel) + "-" + std::to_string(c.nSeed) + ".txt";
			FILE *pOut = fopen(sOut.c_str(), "w");
			for (int y = 0; y < DMAXY; y++) {
				for (int x = 0; x < DMAXX; x++)
					fprintf(pOut, "%3d%c", dungeon[x][y], dungeon[x][y] == (BYTE)aDun[2 + x + DMAXX * y] ? ' ' : '*');
				fprintf(pOut, "   ");
				for (int x = 0; x < DMAXX; x++)
					fprintf(pOut, "%3d ", (BYTE)aDun[2 + x + DMAXX * y]);
				fprintf(pOut, "\n");
			}
			fclose(pOut);
		}
		if (nBad || nBadTrans) {
			printf("FAIL  %s: %d megatiles differ (first at %d,%d), %d room indexes\n", c.szName, nBad, nFirstX, nFirstY, nBadTrans);
			++nFailed;
		} else {
			printf("ok    %s\n", c.szName);
			++nPassed;
		}
	}
	printf("%s build: %d match, %d differ, %d are the other game's\n", bHellfireBuild ? "Hellfire" : "Diablo", nPassed, nFailed, nSkipped);
	return nFailed ? 1 : 0;
}
