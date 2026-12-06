/* The Darkening: stands in for Storm's header, which monster.cpp includes and whose functions the monster code
 * the Darkening uses does not call. */
#pragma once
#define LEAVE_ENDING 0x40000004
BOOL __stdcall SNetLeaveGame(int type);
