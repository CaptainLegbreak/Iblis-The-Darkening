/* The rest of Diablo's game as far as Devilution's monster code (monster.cpp, monstdat.cpp, themes.cpp, path.cpp)
 * reaches it, for the Darkening (native/CHANGES.md). GetDirection (engine.cpp), SolidLoc and PosOkPlayer (player.cpp) are
 * Devilution's, copied unchanged: placement and the AI depend on them. Everything else stands in: graphics, sound,
 * the network, items, missiles and lights do nothing here (the engine does them, or D7's later steps will), and none
 * of them draws a random number in Diablo while monsters are placed or think. */
#include "all.h"
#include "../devilution/3rdParty/Storm/Source/storm.h"
#include "IblisModApi.h"
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cctype>

int gnLevelTypeTbl[NUMLEVELS];
int DebugMonsters[10];
BOOLEAN UseCowFarmer;
BOOLEAN UseTheoQuest;
const TextDataStruct alltext[1] = { 0 };
BOOLEAN cineflag;
BOOL deathflag;
int debugmonsttypes;
BYTE gbActivePlayers = 1;
BOOLEAN gbMusicOn;
BOOL gbProcessPlayers;
BOOL gbRunGame = TRUE;
BOOLEAN gbSoundOn;
ItemStruct item[MAXITEMS + 1];
char lightmax = 15;   /* lighting.cpp: 15, or 3 with light4flag */
BOOL loop_movie;
MissileStruct missile[MAXMISSILES];
int missileactive[MAXMISSILES];
BOOL monstdebug;
int myplr;
int nummissiles;
int pcursmonst = -1;
BOOL pinfoflag;
#ifdef HELLFIRE
static PlayerStruct sgPlayers[MAX_PLRS];
PlayerStruct *plr = sgPlayers;
#else
PlayerStruct plr[MAX_PLRS];
#endif
char tempstr[256];

/* engine.cpp, unchanged */
int GetDirection(int x1, int y1, int x2, int y2)
{
	int mx, my;
	int md, ny;

	mx = x2 - x1;
	my = y2 - y1;

	if (mx >= 0) {
		if (my >= 0) {
			md = DIR_S;
			if (2 * mx < my)
				md = DIR_SW;
		} else {
			my = -my;
			md = DIR_E;
			if (2 * mx < my)
				md = DIR_NE;
		}
		if (2 * my < mx)
			return DIR_SE;
	} else {
		if (my >= 0) {
			ny = -mx;
			md = DIR_W;
			if (2 * ny < my)
				md = DIR_SW;
		} else {
			ny = -mx;
			my = -my;
			md = DIR_N;
			if (2 * ny < my)
				md = DIR_NE;
		}
		if (2 * my < ny)
			return DIR_NW;
	}

	return md;
}

/* player.cpp, unchanged */
BOOL SolidLoc(int x, int y)
{
#if !defined(HELLFIRE) && VERSION >= 105
	if (x < 0 || y < 0 || x >= MAXDUNX || y >= MAXDUNY) {
		return FALSE;
	}
#endif

	return nSolidTable[dPiece[x][y]];
}

BOOL PosOkPlayer(int pnum, int x, int y)
{
	BOOL PosOK;
	DWORD p;
	char bv;

#ifndef HELLFIRE
	PosOK = FALSE;
	if (x >= 0 && x < MAXDUNX && y >= 0 && y < MAXDUNY && !SolidLoc(x, y) && dPiece[x][y] != 0) {
#else
	if (dPiece[x][y] == 0)
		return FALSE;
	if (SolidLoc(x, y))
		return FALSE;
#endif
		if (dPlayer[x][y] != 0) {
			if (dPlayer[x][y] > 0) {
				p = dPlayer[x][y] - 1;
			} else {
				p = -(dPlayer[x][y] + 1);
			}
			if (p != pnum
#ifndef HELLFIRE
			    && p < MAX_PLRS
#endif
			    && plr[p]._pHitPoints != 0) {
				return FALSE;
			}
		}

		if (dMonster[x][y] != 0) {
			if (currlevel == 0) {
				return FALSE;
			}
			if (dMonster[x][y] <= 0) {
				return FALSE;
			}
			if ((monster[dMonster[x][y] - 1]._mhitpoints >> 6) > 0) {
				return FALSE;
			}
		}

		if (dObject[x][y] != 0) {
			if (dObject[x][y] > 0) {
				bv = dObject[x][y] - 1;
			} else {
				bv = -(dObject[x][y] + 1);
			}
			if (object[bv]._oSolidFlag) {
				return FALSE;
			}
		}

#ifndef HELLFIRE
		PosOK = TRUE;
	}

	if (!PosOK)
		return FALSE;
#endif
	return TRUE;
}

void AddDead(int dx, int dy, char dv, int ddir) { }
int AddLight(int x, int y, int r) { return 0; }
int AddMissile(int sx, int sy, int dx, int dy, int midir, int mitype, char micaster, int id, int midam, int spllvl) { return -1; }

void AddPanelString(const char *str, BOOL just) { }
void AddPlrMonstExper(int lvl, int exp, char pmask) { }
void ChangeLightOff(int i, int x, int y) { }
void ChangeLightXY(int i, int x, int y) { }
void CheckDungeonClear() { }
void CheckQuestKill(int m, BOOL sendmsg) { }
void Cl2ApplyTrans(BYTE *p, BYTE *ttbl, int nCel) { }
void CreateAmulet(int x, int y, int curlv, BOOL sendmsg, BOOL delta) { }
void CreateMagicWeapon(int x, int y, int imisc, int icurs, BOOL sendmsg, BOOL delta) { }
void CreateRndItem(int x, int y, BOOL onlygood, BOOL sendmsg, BOOL delta) { }
void CreateSpellBook(int x, int y, int ispell, BOOL sendmsg, BOOL delta) { }
void CreateTypeItem(int x, int y, BOOL onlygood, int itype, int imisc, BOOL sendmsg, BOOL delta) { }
void FixPlayerLocation(int pnum, int bDir) { }
void FixPlrWalkTags(int pnum) { }
void FreeMissiles2() { }
void InitMonsterSND(int monst) { }
void InitQTextMsg(int m) { }
int ItemNoFlippy() { return 0; }
DWORD LoadFileWithMem(const char *pszName, BYTE *p) { return 0; }
void LoadMissileGFX(BYTE mi) { }
void NetSendCmdGolem(BYTE mx, BYTE my, BYTE dir, BYTE menemy, int hp, BYTE cl) { }
void NetSendCmdLocParam1(BOOL bHiPri, BYTE bCmd, BYTE x, BYTE y, WORD wParam1) { }
void NetSendCmdMonDmg(BOOL bHiPri, WORD bMon, DWORD dwDam) { }
void NetSendCmdQuest(BOOL bHiPri, BYTE q) { }
void PlayEffect(int i, int mode) { }
void PlayInGameMovie(const char *pszMovie) { }
void PlaySFX(int psfx) { }
ItemStruct *PlrHasItem(int pnum, int item, int &i) { return NULL; }
void RemoveInvItem(int pnum, int iv) { }
void SetPlayerOld(int pnum) { }
void SpawnItem(int m, int x, int y, BOOL sendmsg) { }
void SpawnMapOfDoom(int xx, int yy) { }
void SpawnTheodore(int xx, int yy) { }
void SpawnUnique(int uid, int x, int y) { }
void StartPlrBlock(int pnum, int dir) { }
void StartPlrHit(int pnum, int dam, BOOL forcehit) { }
void SyncPlrKill(int pnum, int earflag) { }
void delta_kill_monster(int mi, BYTE x, BYTE y, BYTE bLevel) { }
void delta_monster_hp(int mi, int hp, BYTE bLevel) { }
BOOL effect_is_playing(int nSFX) { return FALSE; }
void music_start(int nTrack) { }
void music_stop() { }
void play_movie(const char *pszMovie, BOOL user_can_close) { }
int sound_get_or_set_music_volume(int volume) { return 0; }
void stream_stop() { }
BOOL __stdcall SNetLeaveGame(int type) { return TRUE; }
void NetSendCmdParam2(BOOL bHiPri, BYTE bCmd, WORD wParam1, WORD wParam2) { }
void SetAutomapView(int x, int y) { }

/* What objects.cpp reaches beyond placing objects (operating them, drawing, sound, the player): placing draws no random
 * number through these, so they stand in doing nothing (AUDIT 2.1 step 3) */
void AddUnLight(int i) { }
void CalcPlrInv(int p, BOOL Loadgfx) { }
void ChangeLightRadius(int i, int r) { }
void ChangeVisionXY(int id, int x, int y) { }
void CheckStats(int p) { }
void ClrPlrPath(int pnum) { }
void CreateItem(int uid, int x, int y) { }
void CreateMagicArmor(int x, int y, int imisc, int icurs, BOOL sendmsg, BOOL delta) { }
void CreateRndUseful(int pnum, int x, int y, BOOL sendmsg) { }
void GetPlrHandSeed(ItemStruct *h) { }
void GetSuperItemLoc(int x, int y, int &xx, int &yy) { xx = x; yy = y; }
void InitDiabloMsg(char e) { }
void ModifyPlrDex(int p, int l) { }
void ModifyPlrMag(int p, int l) { }
void ModifyPlrStr(int p, int l) { }
void ModifyPlrVit(int p, int l) { }
BOOL MonsterTrapHit(int m, int mindam, int maxdam, int dist, int t, BOOLEAN shift) { return FALSE; }
void NetSendCmdParam1(BOOL bHiPri, BYTE bCmd, WORD wParam1) { }
void NewCursor(int i) { }
int ObjIndex(int x, int y)   /* setmaps.cpp's, as LoadMapObjects (level 16's switches) and AddVileObjs need it */
{
	for (int i = 0; i < nobjects; i++) {
		const int oi = objectactive[i];
		if (object[oi]._ox == x && object[oi]._oy == y)
			return oi;
	}
	app_fatal("ObjIndex: Active object not found at (%d,%d)", x, y);
	return -1;
}
/* An object's sound where it stands, as effects.cpp's PlaySfxLoc plays it: the sound's row in the Darkening's
 * sounds.txt is darkening:<its file, lower case, without the folder and .wav> (tools/translate_sounds.py sound_name;
 * rules/sounds.json keeps the folder for a few), played by the engine at the object being used (Iblis-Engine 0175's
 * ObjectSound; outside an object's use, or with an older engine, nothing). */
extern TSFX sgSFX[];
extern const int gnDarkeningSfx;   // effects_sfx.cpp
extern const IblisEngine *gpEngine;
void PlaySfxLoc(int psfx, int x, int y)
{
	if (psfx < 0 || psfx >= gnDarkeningSfx || !gpEngine || gpEngine->nSize < (int)(offsetof(IblisEngine, ObjectSound) + sizeof(void *))
	    || !gpEngine->ObjectSound)
		return;
	const char *szPath = sgSFX[psfx].pszName;
	const char *szBase = strrchr(szPath, '\\') ? strrchr(szPath, '\\') + 1 : szPath;
	char szFile[64], szName[96];
	size_t n = 0;
	for (; szBase[n] && szBase[n] != '.' && n < sizeof(szFile) - 1; n++)
		szFile[n] = (char)tolower((unsigned char)szBase[n]);
	szFile[n] = 0;
	if (!strcmp(szFile, "invpot") || !strcmp(szFile, "blank") || !strcmp(szFile, "acids1") || !strcmp(szFile, "acids2")) {
		/* the folder too: Sfx\Items\Invpot.wav is darkening:items/invpot */
		const char *szEnd = szBase - 1, *szFolder = szEnd;
		while (szFolder > szPath && szFolder[-1] != '\\')
			szFolder--;
		char szDir[32];
		size_t k = 0;
		for (; szFolder + k < szEnd && k < sizeof(szDir) - 1; k++)
			szDir[k] = (char)tolower((unsigned char)szFolder[k]);
		szDir[k] = 0;
		snprintf(szName, sizeof(szName), "darkening:%s/%s", szDir, szFile);
	} else
		snprintf(szName, sizeof(szName), "darkening:%s", szFile);
	gpEngine->ObjectSound(szName);
}
BOOL PlayerMHit(int pnum, int m, int dist, int mind, int maxd, int mtype, BOOLEAN shift, int earflag
#ifdef HELLFIRE
    , BOOLEAN *blocked
#endif
    ) { return FALSE; }
void SetGoldCurs(int pnum, int i) { }
void SetPlrHandItem(ItemStruct *h, int idata) { }
void SpawnQuestItem(int itemid, int x, int y, int randarea, int selflag) { }
void StartStand(int pnum, int dir) { }
void track_repeat_walk(BOOL rep) { }
void AddPlrExperience(int pnum, int lvl, int exp) { }
void NetSendCmd(BOOL bHiPri, BYTE bCmd) { }
void TakePlrsMoney(int cost) { }
BOOLEAN automapview[DMAXX][DMAXY];
BOOL deltaload;
BOOL drawhpflag;
BOOL dropGoldFlag;
int dropGoldValue;
int force_redraw;
ItemStruct golditem;
char infoclr;
char infostr[256];
BOOLEAN qtextflag;
BYTE sgbMouseDown;
