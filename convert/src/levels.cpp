// Diablo's levels for the Darkening: Old Tristram's squares (tools/convert_levels.py's town, tools/d1_levels.py's d1lvl),
// byte for byte (tools/convert_recipe.py checks it against the Python's)
#include "convert.h"

namespace dkconv {

namespace {

// Hellfire's town.cpp TownCloseHive and TownCloseGrave: the Hive's and the Crypt's squares closed (x, y, dPiece)
const int kHiveClosed[][3] = {
    {78, 60, 0x48a}, {79, 60, 0x4eb}, {78, 61, 0x4ec}, {79, 61, 0x4ed}, {78, 62, 0x4ee}, {79, 62, 0x4ef},
    {78, 63, 0x4f0}, {79, 63, 0x4f1}, {78, 64, 0x4f2}, {79, 64, 0x4f3}, {78, 65, 0x4f4}, {80, 60, 0x4f5},
    {81, 60, 0x4f6}, {80, 61, 0x4f7}, {81, 61, 0x4f8}, {82, 60, 0x4f9}, {83, 60, 0x4fa}, {82, 61, 0x4fb},
    {83, 61, 0x4fc}, {80, 62, 0x4fd}, {81, 62, 0x4fe}, {80, 63, 0x4ff}, {81, 63, 0x500}, {80, 64, 0x501},
    {81, 64, 0x502}, {80, 65, 0x503}, {81, 65, 0x504}, {82, 64, 0x509}, {83, 64, 0x50a}, {82, 65, 0x50b},
    {83, 65, 0x50c}, {82, 62, 0x505}, {83, 62, 0x506}, {82, 63, 0x507}, {83, 63, 0x508}, {84, 61, 0x118},
    {84, 62, 0x118}, {84, 63, 0x118}, {85, 60, 0x118}, {85, 61, 0x118}, {85, 63, 8}, {85, 64, 8},
    {86, 60, 0xd9}, {86, 61, 0x18}, {85, 62, 0x13}, {84, 64, 0x118},
    {36, 21, 0x52b}, {37, 21, 0x52c}, {36, 22, 0x52d}, {37, 22, 0x52e}, {36, 23, 0x52f}, {37, 23, 0x530},
    {36, 24, 0x531}, {37, 24, 0x532}, {35, 21, 0x53b}, {34, 21, 0x53c}};

unsigned int Le16(const std::vector<unsigned char>& a, size_t p)
{
    return a[p] | (a[p + 1] << 8);
}

}  // namespace

// aDuns: sector1s to sector4s (Diablo's), aTil and aSol the town's (Hellfire's)
bool TownLevel(const std::vector<unsigned char> aDuns[4], const std::vector<unsigned char>& aTil,
               const std::vector<unsigned char>& aSol, std::vector<unsigned char>& aOut, std::string& sError)
{
    constexpr int G = 56, W = 2 * G;
    static const int kAt[4][2] = {{46, 46}, {46, 0}, {0, 46}, {0, 0}};
    const size_t nTiles = aTil.size() / 8;
    std::vector<int> aMega(G * G, 0);
    std::vector<int> P(W * W, -1);
    const auto Tile = [&](int t, int k) { return static_cast<int>(Le16(aTil, (t - 1) * 8 + 2 * k)); };
    struct Sector
    {
        int w = 0, h = 0;
        std::vector<int> aRows;
    } aSectors[4];
    for (int s = 0; s < 4; ++s)
    {
        const std::vector<unsigned char>& d = aDuns[s];
        if (d.size() < 4)
        {
            sError = "a town sector too short";
            return false;
        }
        Sector& t = aSectors[s];
        t.w = static_cast<int>(Le16(d, 0));
        t.h = static_cast<int>(Le16(d, 2));
        if (d.size() < 4 + 2ull * t.w * t.h || kAt[s][1] / 2 + t.h > G || kAt[s][0] / 2 + t.w > G)
        {
            sError = "a town sector that doesn't fit the town";
            return false;
        }
        for (int i = 0; i < t.w * t.h; ++i)
            t.aRows.push_back(static_cast<int>(Le16(d, 4 + 2 * i)));
        for (int j = 0; j < t.h; ++j)
            for (int i = 0; i < t.w; ++i)
                aMega[(kAt[s][1] / 2 + j) * G + kAt[s][0] / 2 + i] = t.aRows[j * t.w + i];
    }
    for (int j = 0; j < G; ++j)   // convert_levels.level_json: each megatile its four pillars
        for (int i = 0; i < G; ++i)
        {
            const int t = aMega[j * G + i];
            if (!t)
                continue;
            if (static_cast<size_t>(t) > nTiles)
            {
                sError = "a town megatile the TIL hasn't";
                return false;
            }
            P[(2 * j) * W + 2 * i] = Tile(t, 0);
            P[(2 * j) * W + 2 * i + 1] = Tile(t, 1);
            P[(2 * j + 1) * W + 2 * i] = Tile(t, 2);
            P[(2 * j + 1) * W + 2 * i + 1] = Tile(t, 3);
        }
    for (int& p : P)   // the grass pillar where no sector is
        if (p < 0)
            p = 426;
    std::vector<std::array<int, 3>> aClosed = {{48, 20, 320}, {16, 68, 332}, {16, 70, 331}, {60, 70, 71}};
    for (int x = 36; x < 46; ++x)
        aClosed.push_back({x, 78, 1 + x % 4});
    for (const auto& c : aClosed)   // the warps closed, the well clean
    {
        const int x = c[0], y = c[1];
        if (static_cast<size_t>(c[2]) > nTiles)
        {
            sError = "a town megatile the TIL hasn't";
            return false;
        }
        P[y * W + x] = Tile(c[2], 0);
        P[y * W + x + 1] = Tile(c[2], 1);
        P[(y + 1) * W + x] = Tile(c[2], 2);
        P[(y + 1) * W + x + 1] = Tile(c[2], 3);
    }
    for (const auto& c : kHiveClosed)
        P[c[1] * W + c[0]] = c[2] - 1;
    for (int s = 0; s < 4; ++s)   // a sector's empty megatile is the game's pillar 218
        for (int j = 0; j < aSectors[s].h; ++j)
            for (int i = 0; i < aSectors[s].w; ++i)
                if (!aSectors[s].aRows[j * aSectors[s].w + i])
                    for (int dy = 0; dy < 2; ++dy)
                        for (int dx = 0; dx < 2; ++dx)
                            P[(kAt[s][1] + 2 * j + dy) * W + kAt[s][0] + 2 * i + dx] = 218;
    aOut.assign({'D', '1', 'L', 'V'});
    for (unsigned int v : {1u, static_cast<unsigned int>(W), static_cast<unsigned int>(W)})
        for (int k = 0; k < 4; ++k)
            aOut.push_back(static_cast<unsigned char>(v >> (8 * k)));
    for (int p : P)
    {
        aOut.push_back(static_cast<unsigned char>(p & 0xFF));
        aOut.push_back(static_cast<unsigned char>((p >> 8) & 0xFF));
    }
    for (int p : P)
    {
        if (static_cast<size_t>(p) >= aSol.size())
        {
            sError = "a town pillar the SOL hasn't";
            return false;
        }
        aOut.push_back(aSol[p]);
    }
    return true;
}

}  // namespace dkconv
