/**
 * @file player_stats.cpp
 *
 * From Devilution's Source/player.cpp (commit 3b861c2c), as they are, for the Darkening: each class's most stats
 * (items.cpp's Hellfire premium items look at them; native/CHANGES.md).
 */
#include "all.h"

/** Maps from player_class to maximum stats. */
int MaxStats[NUM_CLASSES][4] = {
	// clang-format off
	{ 250,  50,  60, 100 },
	{  55,  70, 250,  80 },
	{  45, 250,  85,  80 },
#ifdef HELLFIRE
	{ 150,  80, 150,  80 },
	{ 120, 120, 120, 100 },
	{ 255,   0,  55, 150 },
#endif
	// clang-format on
};

int get_max_strength(int i)
{
	return MaxStats[i][ATTRIB_STR];
}

int get_max_magic(int i)
{
	return MaxStats[i][ATTRIB_MAG];
}

int get_max_dexterity(int i)
{
	return MaxStats[i][ATTRIB_DEX];
}
