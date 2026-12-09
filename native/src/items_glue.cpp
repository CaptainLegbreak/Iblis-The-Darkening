/* What Devilution's items.cpp (whole, native/devilution/Source/items.cpp) reaches in the rest of Diablo's game, for the
 * Darkening's stores: the stores' item lists (stores.cpp's, kept per player in darkening_stores.cpp) and stand-ins for
 * the screen, the network, the cursor and the player's graphics, which do nothing here (the engine has the player and
 * draws). Storm's registry keeps nothing: Hellfire's Cornerstone of the World isn't in the Darkening. None of these
 * draws a random number in Diablo. (native/CHANGES.md) */
#include "all.h"

ItemStruct smithitem[SMITH_ITEMS];
ItemStruct premiumitem[SMITH_PREMIUM_ITEMS];
int numpremium;
int premiumlevel;
ItemStruct witchitem[WITCH_ITEMS];
ItemStruct healitem[20];
ItemStruct boyitem;
int boylevel;
extern "C" ItemStruct dki_golditem;   // items.cpp's golditem (src/items_names.h)
ItemStruct dki_golditem;

BOOL chrflag;
BOOL invflag;
BOOL sbookflag;
BOOL drawmanaflag;
int cursmx;
int cursmy;
BYTE *gpBuffer;
BYTE *pSTextBoxCels;
int nBuffWTbl[1024];
int SStringY[24];
char gszProgKey[] = "Diablo";

BOOL AutoPlace(int pnum, int ii, int sx, int sy, BOOL saveflag) { return FALSE; }
void CelDraw(int sx, int sy, BYTE *pCelBuff, int nCel, int nWidth) { }
void ChangeVisionRadius(int id, int r) { }
void DeltaAddItem(int ii) { }
void LoadPlrGFX(int pnum, player_graphic gfxflag) { }
void NetSendCmdDItem(BOOL bHiPri, int ii) { }
void NetSendCmdLoc(BOOL bHiPri, BYTE bCmd, BYTE x, BYTE y) { }
void PackItem(PkItemStruct *id, ItemStruct *is) { }
void UnPackItem(PkItemStruct *is, ItemStruct *id) { }
void PrintChar(int nOffset, int nCel, char col) { }
void SetCursor_(int i) { }
void SetPlayerHitPoints(int pnum, int val) { }
void SetPlrAnims(int pnum) { }
void StripTopGold(int pnum) { }
void doom_init() { }
extern "C" int __stdcall SRegLoadData(const char *keyname, const char *valuename, int size, unsigned char *lpData, unsigned char flags, unsigned long *lpcbData) { return 0; }
extern "C" int __stdcall SRegSaveData(const char *keyname, const char *valuename, int size, unsigned char *lpData, unsigned long cbData) { return 0; }
