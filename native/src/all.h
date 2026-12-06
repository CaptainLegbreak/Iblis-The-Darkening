/* The Darkening's native code: stands in for Devilution's Source/all.h, so its level generators
 * (native/devilution/Source/drlg_l1.cpp ... drlg_l4.cpp, gendung.cpp) compile as they are, alone. Only the headers
 * they use; what they call in the rest of the game is in devilution_glue.cpp. */
#ifndef __ALL_H__
#define __ALL_H__
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>
#include <ddraw.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <math.h>
#ifdef _MSC_VER
#pragma warning(disable : 4305 4018 4700 4244 4146 4996 4309 4267 4302 4334)
#endif
/* built twice: with HELLFIRE as Hellfire 1.01 makes its levels, without as Diablo 1.09 does (native/README.md) */
#include "../devilution/defs.h"
#include "../devilution/enums.h"
#include "../devilution/structs.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "../devilution/Source/drlg_l1.h"
#include "../devilution/Source/drlg_l2.h"
#include "../devilution/Source/drlg_l3.h"
#include "../devilution/Source/drlg_l4.h"
#include "../devilution/Source/engine.h"
#include "../devilution/Source/gendung.h"
#include "../devilution/Source/lighting.h"
#include "../devilution/Source/monster.h"
#include "../devilution/Source/objects.h"
#include "../devilution/Source/quests.h"
#include "../devilution/Source/setmaps.h"
#include "../devilution/Source/themes.h"
#include "../devilution/Source/trigs.h"
/* from multi.h, appfat.h, diablo.h and items.h */
extern BYTE gbMaxPlayers;
extern DWORD glSeedTbl[NUMLEVELS];
extern BOOL svgamode;
extern BOOL light4flag;
extern BOOL leveldebug;
#ifdef HELLFIRE
extern CornerStoneStruct CornerStone;
#endif
BOOL delta_quest_inited(int i);
void app_fatal(const char *pszFmt, ...);
#ifdef __cplusplus
}
#endif
#endif
