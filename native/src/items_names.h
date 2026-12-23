/* The Darkening: forced into Devilution's items.cpp alone (native/CMakeLists.txt). Its functions and data that the
 * rest of the native code has as stand-ins (src/devilution_stubs.cpp: the level generators and the monsters' code
 * must not make Diablo's items, the engine does) take a prefix here, so items.cpp is kept whole and unchanged and the
 * stores call it as dki_... (native/CHANGES.md). */
#ifndef DARKENING_ITEMS_NAMES_H
#define DARKENING_ITEMS_NAMES_H
#define CalcPlrInv dki_CalcPlrInv
#define CreateAmulet dki_CreateAmulet
#define CreateItem dki_CreateItem
#define CreateMagicArmor dki_CreateMagicArmor
#define CreateMagicWeapon dki_CreateMagicWeapon
#define CreateRndItem dki_CreateRndItem
#define CreateRndUseful dki_CreateRndUseful
#define CreateSpellBook dki_CreateSpellBook
#define CreateTypeItem dki_CreateTypeItem
#define GetPlrHandSeed dki_GetPlrHandSeed
#define GetSuperItemLoc dki_GetSuperItemLoc
#define ItemNoFlippy dki_ItemNoFlippy
#define SetPlrHandItem dki_SetPlrHandItem
#define SpawnItem dki_SpawnItem
#define SpawnMapOfDoom dki_SpawnMapOfDoom
#define SpawnQuestItem dki_SpawnQuestItem
#define SpawnTheodore dki_SpawnTheodore
#define SpawnUnique dki_SpawnUnique
#define item dki_item
#define golditem dki_golditem
#define CornerStone dki_CornerStone
/* Storm's registry calls, for Hellfire's Cornerstone of the World (src/items_glue.cpp: the Darkening keeps nothing there) */
#ifdef __cplusplus
extern "C" {
#endif
#ifdef _WIN32
#define D1_DWORD unsigned long   /* windows.h\'s DWORD, not yet included here */
#else
#define D1_DWORD unsigned int
#endif
int __stdcall SRegLoadData(const char *keyname, const char *valuename, int size, unsigned char *lpData, unsigned char flags, D1_DWORD *lpcbData);
int __stdcall SRegSaveData(const char *keyname, const char *valuename, int size, unsigned char *lpData, D1_DWORD cbData);
#ifdef __cplusplus
}
#endif
#endif
