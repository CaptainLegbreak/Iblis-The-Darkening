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

}  // namespace dkconv
