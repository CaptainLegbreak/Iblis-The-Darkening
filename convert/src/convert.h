// The Darkening's converter (docs/CONVERTER.md): the mod's art and sound made from the player's own Diablo and
// Hellfire archives, by the recipe tools/convert_recipe.py writes (mod/convert/recipe.txt).
#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include "mpq.h"

namespace dkconv {

// tools/d2_wav.py: a sound as 16-bit 22,050 Hz. false (and the sound as it was) when it is already, or isn't PCM.
bool Wav16(const std::vector<unsigned char>& aIn, std::vector<unsigned char>& aOut);

// tools/convert_sprites.py's to_dc6: a CEL or CL2 sprite as a DC6 (rules/art_fix.json's width and shift given)
bool SpriteToDc6(const std::vector<unsigned char>& aIn, bool bCl2, int nWidth, int nDx, int nDy,
                 std::vector<unsigned char>& aOut, std::string& sError);

// tools/convert_ui.py: a menu picture (PCX) as a one-frame DC6, and its palette as pal.dat
bool PcxToDc6(const std::vector<unsigned char>& aIn, std::vector<unsigned char>& aOut, std::string& sError);
// tools/convert_derived.py: Diablo's colours to Diablo II's nearest, and a DC6 made of converted sprites' frames
void RemapTable(const std::vector<unsigned char>& d1, const std::vector<unsigned char>& d2, bool bSameOrder,
                unsigned char aTable[256]);
struct MapFrame
{
    size_t nInput, nFrame;
    int nLift;
};
bool AssembleDc6(const std::vector<std::vector<unsigned char>>& aSprites, const unsigned char* pTable,
                 const std::vector<std::vector<MapFrame>>& aMap, std::vector<unsigned char>& aOut,
                 std::string& sError);
bool PcxPalette(const std::vector<unsigned char>& aIn, std::vector<unsigned char>& aOut, std::string& sError);

}  // namespace dkconv
