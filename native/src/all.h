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
#include <time.h>   /* objects.cpp: the Hellfire shrine that looks at the date */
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
#include "../devilution/Source/appfat.h"
#include "../devilution/Source/automap.h"
#include "../devilution/Source/capture.h"
#include "../devilution/Source/codec.h"
#include "../devilution/Source/control.h"
#include "../devilution/Source/cursor.h"
#include "../devilution/Source/dead.h"
#include "../devilution/Source/debug.h"
#include "../devilution/Source/diablo.h"
#include "../devilution/Source/doom.h"
#include "../devilution/Source/drlg_l1.h"
#include "../devilution/Source/drlg_l2.h"
#include "../devilution/Source/drlg_l3.h"
#include "../devilution/Source/drlg_l4.h"
#include "../devilution/Source/dthread.h"
#include "../devilution/Source/dx.h"
#include "../devilution/Source/effects.h"
#include "../devilution/Source/encrypt.h"
#include "../devilution/Source/engine.h"
#include "../devilution/Source/error.h"
#include "../devilution/Source/fault.h"
#include "../devilution/Source/gamemenu.h"
#include "../devilution/Source/gendung.h"
#include "../devilution/Source/gmenu.h"
#include "../devilution/Source/help.h"
#include "../devilution/Source/init.h"
#include "../devilution/Source/interfac.h"
#include "../devilution/Source/inv.h"
#include "../devilution/Source/itemdat.h"
#include "../devilution/Source/items.h"
#include "../devilution/Source/lighting.h"
#include "../devilution/Source/loadsave.h"
#include "../devilution/Source/logging.h"
#include "../devilution/Source/mainmenu.h"
#include "../devilution/Source/minitext.h"
#include "../devilution/Source/misdat.h"
#include "../devilution/Source/missiles.h"
#include "../devilution/Source/monstdat.h"
#include "../devilution/Source/monster.h"
#include "../devilution/Source/movie.h"
#include "../devilution/Source/mpqapi.h"
#include "../devilution/Source/msg.h"
#include "../devilution/Source/msgcmd.h"
#include "../devilution/Source/multi.h"
#include "../devilution/Source/nthread.h"
#include "../devilution/Source/objdat.h"
#include "../devilution/Source/objects.h"
#include "../devilution/Source/pack.h"
#include "../devilution/Source/palette.h"
#include "../devilution/Source/path.h"
#include "../devilution/Source/pfile.h"
#include "../devilution/Source/player.h"
#include "../devilution/Source/plrmsg.h"
#include "../devilution/Source/portal.h"
#include "../devilution/Source/quests.h"
#include "../devilution/Source/restrict.h"
#include "../devilution/Source/scrollrt.h"
#include "../devilution/Source/setmaps.h"
#include "../devilution/Source/sha.h"
#include "../devilution/Source/sound.h"
#include "../devilution/Source/spelldat.h"
#include "../devilution/Source/spells.h"
#include "../devilution/Source/stores.h"
#include "../devilution/Source/sync.h"
#include "../devilution/Source/textdat.h"
#include "../devilution/Source/themes.h"
#include "../devilution/Source/tmsg.h"
#include "../devilution/Source/town.h"
#include "../devilution/Source/towners.h"
#include "../devilution/Source/track.h"
#include "../devilution/Source/trigs.h"
#include "../devilution/Source/wave.h"
#include "../devilution/Source/render.h"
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
