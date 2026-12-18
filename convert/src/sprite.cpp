// Diablo's sprites (CEL, CL2) as Diablo II's DC6: tools/convert_sprites.py's to_dc6, with tools/d1sprite.py's
// decoder and tools/dc6.py's writer, byte for byte (tools/convert_recipe.py checks every file against the Python's).
#include "convert.h"

#include <cstring>

namespace dkconv {

namespace {

constexpr short kNone = -1;   // a transparent pixel (Python's None)

struct Frame
{
    int nWidth = 0, nHeight = 0;
    std::vector<short> aPixels;   // rows top first
    short At(int x, int y) const { return aPixels[static_cast<size_t>(y) * nWidth + x]; }
};

using Bytes = std::vector<unsigned char>;

unsigned int U32(const Bytes& a, size_t p)
{
    return a[p] | (a[p + 1] << 8) | (a[p + 2] << 16) | (static_cast<unsigned int>(a[p + 3]) << 24);
}

unsigned int U16(const Bytes& a, size_t p)
{
    return a[p] | (a[p + 1] << 8);
}

Bytes Slice(const Bytes& a, size_t nFrom, size_t nTo)   // Python's a[nFrom:nTo]
{
    nTo = std::min(nTo, a.size());
    if (nFrom >= nTo)
        return Bytes();
    return Bytes(a.begin() + nFrom, a.begin() + nTo);
}

// d1sprite.groups
bool Groups(const Bytes& aData, std::vector<std::vector<Bytes>>& aOut, std::string& sError)
{
    if (aData.size() < 4)
    {
        sError = "too short for a sprite";
        return false;
    }
    const unsigned int n = U32(aData, 0);
    std::vector<size_t> aOffsets;
    if (4ull * n + 8 <= aData.size() && U32(aData, 4ull * n + 4) == aData.size())
        aOffsets.push_back(0);
    else
        for (unsigned int g = 0; g < n / 4; ++g)
        {
            if (4ull * g + 4 > aData.size())
            {
                sError = "a group list past the file's end";
                return false;
            }
            aOffsets.push_back(U32(aData, 4ull * g));
        }
    for (size_t nBase : aOffsets)
    {
        const Bytes aBlob = Slice(aData, nBase, aData.size());
        aOut.emplace_back();
        if (aBlob.size() < 8)
            continue;
        const unsigned long long nCount = U32(aBlob, 0);
        if (4 * nCount + 8 > aBlob.size())
        {
            sError = "a truncated sprite";
            return false;
        }
        for (unsigned long long i = 0; i < nCount; ++i)
            aOut.back().push_back(Slice(aBlob, U32(aBlob, 4 + 4 * i), U32(aBlob, 8 + 4 * i)));
    }
    return true;
}

struct Run
{
    size_t nHere;
    int nTransparent;
    Bytes aPixels;
};

// d1sprite._runs, all of them
bool Runs(const Bytes& f, size_t nStart, bool bCl2, std::vector<Run>& aOut)
{
    size_t p = nStart;
    while (p < f.size())
    {
        const unsigned int n = f[p];
        const size_t nHere = p++;
        if (bCl2)
        {
            if (n < 0x80)
                aOut.push_back({nHere, static_cast<int>(n), Bytes()});
            else if (n <= 0xBE)
            {
                if (p >= f.size())
                    return false;   // Python: IndexError
                aOut.push_back({nHere, 0, Bytes(0xBF - n, f[p])});
                ++p;
            }
            else
            {
                const size_t k = 256 - n;
                aOut.push_back({nHere, 0, Slice(f, p, p + k)});
                p += k;
            }
        }
        else if (n < 0x80)
        {
            aOut.push_back({nHere, 0, Slice(f, p, p + n)});
            p += n;
        }
        else
            aOut.push_back({nHere, static_cast<int>(256 - n), Bytes()});
    }
    return true;
}

bool HasHeader(const Bytes& f)
{
    return f.size() >= 10 && U16(f, 0) == 10;
}

// d1sprite.frame_width, without the hint (decode never passes one). 0: none found.
int FrameWidth(const Bytes& f, bool bCl2, const std::vector<Run>& aRuns)
{
    const bool bHeader = HasHeader(f);
    if (bHeader && U16(f, 2))
    {
        const size_t nMark = U16(f, 2);
        long long nCount = 0;
        for (const Run& r : aRuns)
        {
            if (r.nHere >= nMark)
                break;
            nCount += r.nTransparent + static_cast<long long>(r.aPixels.size());
        }
        if (nCount % 32 == 0)
            return static_cast<int>(nCount / 32);
    }
    long long nTotal = 0;
    for (const Run& r : aRuns)
        nTotal += r.nTransparent + static_cast<long long>(r.aPixels.size());
    for (int w = 8; w < 700; ++w)
    {
        if (nTotal % w)
            continue;
        if (bCl2)
            return w;
        long long x = 0;
        bool bOk = true;
        for (const Run& r : aRuns)
        {
            x += r.nTransparent + static_cast<long long>(r.aPixels.size());
            if (x > w)
            {
                bOk = false;
                break;
            }
            if (x == w)
                x = 0;
        }
        if (bOk && x == 0)
            return w;
    }
    return 0;
}

// d1sprite.decode
bool Decode(const Bytes& f, bool bCl2, int nWidth, Frame& tOut, std::string& sError)
{
    std::vector<Run> aRuns;
    if (!Runs(f, HasHeader(f) ? 10 : 0, bCl2, aRuns))
    {
        sError = "a frame ends inside a run";
        return false;
    }
    const int w = nWidth ? nWidth : FrameWidth(f, bCl2, aRuns);
    if (!w)
    {
        sError = "cannot find the frame width";
        return false;
    }
    std::vector<short> aFlat;
    for (const Run& r : aRuns)
    {
        aFlat.insert(aFlat.end(), r.nTransparent, kNone);
        aFlat.insert(aFlat.end(), r.aPixels.begin(), r.aPixels.end());
    }
    const int h = static_cast<int>(aFlat.size() / w);
    tOut.nWidth = w;
    tOut.nHeight = h;
    tOut.aPixels.resize(static_cast<size_t>(w) * h);
    for (int y = 0; y < h; ++y)   // bottom row first in the file
        std::memcpy(&tOut.aPixels[static_cast<size_t>(y) * w], &aFlat[static_cast<size_t>(h - 1 - y) * w], w * sizeof(short));
    return true;
}

// convert_sprites.crop: the frame cut to its pixels, and its offsets
void Crop(const Frame& f, Frame& tOut, int& nOx, int& nOy)
{
    int y0 = -1, y1 = -1, x0 = f.nWidth, x1 = -1;
    for (int y = 0; y < f.nHeight; ++y)
        for (int x = 0; x < f.nWidth; ++x)
            if (f.At(x, y) != kNone)
            {
                if (y0 < 0)
                    y0 = y;
                y1 = y + 1;
                x0 = std::min(x0, x);
                x1 = std::max(x1, x + 1);
            }
    if (y0 < 0)
    {
        tOut.nWidth = tOut.nHeight = 1;
        tOut.aPixels.assign(1, kNone);
        nOx = nOy = 0;
        return;
    }
    tOut.nWidth = x1 - x0;
    tOut.nHeight = y1 - y0;
    tOut.aPixels.resize(static_cast<size_t>(tOut.nWidth) * tOut.nHeight);
    for (int y = 0; y < tOut.nHeight; ++y)
        for (int x = 0; x < tOut.nWidth; ++x)
            tOut.aPixels[static_cast<size_t>(y) * tOut.nWidth + x] = f.At(x0 + x, y0 + y);
    nOx = x0 - f.nWidth / 2;   // Python's // : the widths are positive
    nOy = -(f.nHeight - y1);
}

// dc6.encode_rows
void EncodeRows(const Frame& f, Bytes& aOut)
{
    for (int y = f.nHeight - 1; y >= 0; --y)
    {
        int nEnd = f.nWidth;
        while (nEnd > 0 && f.At(nEnd - 1, y) == kNone)
            --nEnd;
        int x = 0;
        while (x < nEnd)
        {
            if (f.At(x, y) == kNone)
            {
                int n = 0;
                while (x < nEnd && f.At(x, y) == kNone && n < 0x7F)
                {
                    ++n;
                    ++x;
                }
                aOut.push_back(static_cast<unsigned char>(0x80 | n));
            }
            else
            {
                const int nStart = x;
                while (x < nEnd && f.At(x, y) != kNone && x - nStart < 0x7F)
                    ++x;
                aOut.push_back(static_cast<unsigned char>(x - nStart));
                for (int i = nStart; i < x; ++i)
                    aOut.push_back(static_cast<unsigned char>(f.At(i, y)));
            }
        }
        aOut.push_back(0x80);
    }
}

void Put32(Bytes& a, int n)
{
    const unsigned int u = static_cast<unsigned int>(n);
    a.push_back(u & 0xFF);
    a.push_back((u >> 8) & 0xFF);
    a.push_back((u >> 16) & 0xFF);
    a.push_back(u >> 24);
}

struct Cut
{
    Frame f;
    int nOx = 0, nOy = 0;
};

// dc6.write, the frames with their offsets
void WriteDc6(const std::vector<std::vector<Cut>>& aDirs, Bytes& aOut)
{
    size_t nFrames = 0;
    for (const auto& d : aDirs)
        nFrames = std::max(nFrames, d.size());
    Bytes aHead;
    Put32(aHead, 6);
    Put32(aHead, 1);
    Put32(aHead, 0);
    aHead.insert(aHead.end(), 4, 0xEE);
    Put32(aHead, static_cast<int>(aDirs.size()));
    Put32(aHead, static_cast<int>(nFrames));
    std::vector<Bytes> aBlocks;
    Cut tEmpty;
    tEmpty.f.nWidth = tEmpty.f.nHeight = 1;
    tEmpty.f.aPixels.assign(1, kNone);
    for (const auto& d : aDirs)
        for (size_t i = 0; i < nFrames; ++i)
        {
            const Cut& c = i < d.size() ? d[i] : tEmpty;
            Bytes aRows;
            EncodeRows(c.f, aRows);
            Bytes b;
            for (int v : {0, c.f.nWidth, c.f.nHeight, c.nOx, c.nOy, 0, 0, static_cast<int>(aRows.size())})
                Put32(b, v);
            b.insert(b.end(), aRows.begin(), aRows.end());
            b.insert(b.end(), 3, 0xEE);
            aBlocks.push_back(std::move(b));
        }
    aOut = aHead;
    size_t nPos = aHead.size() + 4 * aBlocks.size();
    for (const Bytes& b : aBlocks)
    {
        Put32(aOut, static_cast<int>(nPos));
        nPos += b.size();
    }
    for (const Bytes& b : aBlocks)
        aOut.insert(aOut.end(), b.begin(), b.end());
}

// An 8-bit PCX as Pillow reads it (PcxImagePlugin, PcxDecode.c): its pixels and its palette. false: not one.
bool ReadPcx(const Bytes& a, Frame& tOut, Bytes& aPalette, std::string& sError)
{
    if (a.size() < 128 + 769 || a[0] != 10 || a[1] != 5 || a[3] != 8 || a[65] != 1)
    {
        sError = "not an 8-bit PCX";
        return false;
    }
    const int x0 = static_cast<short>(U16(a, 4)), y0 = static_cast<short>(U16(a, 6));
    const int x1 = static_cast<short>(U16(a, 8)) + 1, y1 = static_cast<short>(U16(a, 10)) + 1;
    if (x1 <= x0 || y1 <= y0)
    {
        sError = "a bad PCX size";
        return false;
    }
    const size_t nPal = a.size() - 769;
    if (a[nPal] != 12)
    {
        sError = "a PCX without its palette";
        return false;
    }
    bool bGrey = true;
    for (int i = 0; i < 256 && bGrey; ++i)
        bGrey = a[nPal + 1 + i * 3] == i && a[nPal + 2 + i * 3] == i && a[nPal + 3 + i * 3] == i;
    if (bGrey)
    {
        sError = "a grey PCX";
        return false;
    }
    aPalette.assign(a.begin() + nPal + 1, a.end());
    const int w = x1 - x0, h = y1 - y0;
    size_t nStride = w;
    if (U16(a, 66) != nStride)
        nStride += nStride % 2;
    tOut.nWidth = w;
    tOut.nHeight = h;
    tOut.aPixels.assign(static_cast<size_t>(w) * h, 0);
    Bytes aLine(nStride);
    size_t p = 128, x = 0;
    int y = 0;
    while (y < h)
    {
        if (p >= a.size())
        {
            sError = "a PCX that ends early";
            return false;
        }
        if ((a[p] & 0xC0) == 0xC0)
        {
            if (p + 1 >= a.size())
            {
                sError = "a PCX that ends early";
                return false;
            }
            for (int n = a[p] & 0x3F; n > 0 && x < nStride; --n)
                aLine[x++] = a[p + 1];
            p += 2;
        }
        else
            aLine[x++] = a[p++];
        if (x >= nStride)
        {
            for (int i = 0; i < w; ++i)
                tOut.aPixels[static_cast<size_t>(y) * w + i] = aLine[i];
            x = 0;
            ++y;
        }
    }
    return true;
}

}  // namespace

// tools/convert_ui.py: a menu picture as a one-frame DC6, every pixel opaque, at offset 0, 0
bool PcxToDc6(const Bytes& aIn, Bytes& aOut, std::string& sError)
{
    std::vector<std::vector<Cut>> aDirs(1, std::vector<Cut>(1));
    Bytes aPalette;
    if (!ReadPcx(aIn, aDirs[0][0].f, aPalette, sError))
        return false;
    WriteDc6(aDirs, aOut);
    return true;
}

// tools/convert_ui.py: a menu picture's palette as pal.dat, blue, green, red
bool PcxPalette(const Bytes& aIn, Bytes& aOut, std::string& sError)
{
    Frame f;
    Bytes aPalette;
    if (!ReadPcx(aIn, f, aPalette, sError))
        return false;
    for (int i = 0; i < 256; ++i)
        for (int c : {2, 1, 0})
            aOut.push_back(aPalette[i * 3 + c]);
    return true;
}

// convert_sprites.to_dc6. nWidth: rules/art_fix.json's true width (0: found from the frames); nDx, nDy: its shift.
bool SpriteToDc6(const Bytes& aIn, bool bCl2, int nWidth, int nDx, int nDy, Bytes& aOut, std::string& sError)
{
    static const int kD1ToD2Dirs[8] = {1, 3, 5, 7, 0, 2, 4, 6};
    std::vector<std::vector<Bytes>> aGroups;
    if (!Groups(aIn, aGroups, sError))
        return false;
    std::vector<std::vector<Cut>> aDirs(aGroups.size());
    for (size_t g = 0; g < aGroups.size(); ++g)
    {
        const size_t nFrom = aGroups.size() == 8 ? kD1ToD2Dirs[g] : g;
        for (const Bytes& aFrame : aGroups[nFrom])
        {
            Frame tFull;
            if (!Decode(aFrame, bCl2, nWidth, tFull, sError))
                return false;
            Cut c;
            Crop(tFull, c.f, c.nOx, c.nOy);
            c.nOx += nDx;
            c.nOy += nDy;
            aDirs[g].push_back(std::move(c));
        }
    }
    if (aDirs.empty())
    {
        sError = "a sprite with no frames";
        return false;
    }
    WriteDc6(aDirs, aOut);
    return true;
}

}  // namespace dkconv

namespace dkconv {

// tools/convert_derived.py's remap_table: each of Diablo's colours (d1, red, green, blue) to the nearest of Diablo II's
// (d2, pal.dat: blue, green, red), 0 never chosen; bSameOrder reads both as stored (tools/player_sprites.py's)
void RemapTable(const Bytes& d1, const Bytes& d2, bool bSameOrder, unsigned char aTable[256])
{
    for (int i = 0; i < 256; ++i)
    {
        int nBest = 1;
        long nBestDistance = -1;
        for (int j = 1; j < 256; ++j)
        {
            long nDistance = 0;
            for (int c = 0; c < 3; ++c)
            {
                const int x = d1[i * 3 + c], y = bSameOrder ? d2[j * 3 + c] : d2[j * 3 + 2 - c];
                nDistance += static_cast<long>(x - y) * (x - y);
            }
            if (nBestDistance < 0 || nDistance < nBestDistance)
            {
                nBest = j;
                nBestDistance = nDistance;
            }
        }
        aTable[i] = static_cast<unsigned char>(nBest);
    }
}

namespace {

struct Block
{
    const unsigned char* p;
    size_t nSize;   // the header, the rows and the 3-byte terminator
};

bool Dc6Blocks(const Bytes& a, std::vector<Block>& aOut, std::string& sError)
{
    if (a.size() < 24)
    {
        sError = "a DC6 too short";
        return false;
    }
    const unsigned long long n = static_cast<unsigned long long>(U32(a, 16)) * U32(a, 20);
    if (24 + 4 * n > a.size())
    {
        sError = "a DC6's frame list past its end";
        return false;
    }
    for (unsigned long long i = 0; i < n; ++i)
    {
        const size_t p = U32(a, 24 + 4 * i);
        if (p + 32 > a.size())
        {
            sError = "a DC6 frame past its end";
            return false;
        }
        const size_t nLength = U32(a, p + 28);
        if (p + 35 + nLength > a.size())
        {
            sError = "a DC6 frame past its end";
            return false;
        }
        aOut.push_back({a.data() + p, 35 + nLength});
    }
    return true;
}

}  // namespace

// tools/convert_derived.py's assemble: the frames aMap names (per direction: input, frame, lift) out of the sprites,
// raised and recoloured, as one DC6
bool AssembleDc6(const std::vector<Bytes>& aSprites, const unsigned char* pTable,
                 const std::vector<std::vector<MapFrame>>& aMap, Bytes& aOut, std::string& sError)
{
    std::vector<std::vector<Block>> aBlocks(aSprites.size());
    for (size_t i = 0; i < aSprites.size(); ++i)
        if (!Dc6Blocks(aSprites[i], aBlocks[i], sError))
            return false;
    if (aMap.empty())
    {
        sError = "a map with no directions";
        return false;
    }
    const size_t nFrames = aMap[0].size();
    aOut.clear();
    Put32(aOut, 6);
    Put32(aOut, 1);
    Put32(aOut, 0);
    aOut.insert(aOut.end(), 4, 0xEE);
    Put32(aOut, static_cast<int>(aMap.size()));
    Put32(aOut, static_cast<int>(nFrames));
    size_t nPos = aOut.size() + 4 * aMap.size() * nFrames;
    for (const auto& d : aMap)
    {
        if (d.size() != nFrames)
        {
            sError = "a map whose directions differ in length";
            return false;
        }
        for (const MapFrame& f : d)
        {
            if (f.nInput >= aBlocks.size() || f.nFrame >= aBlocks[f.nInput].size())
            {
                sError = "a map naming a frame the sprite hasn't";
                return false;
            }
            Put32(aOut, static_cast<int>(nPos));
            nPos += aBlocks[f.nInput][f.nFrame].nSize;
        }
    }
    for (const auto& d : aMap)
        for (const MapFrame& f : d)
        {
            const Block& b = aBlocks[f.nInput][f.nFrame];
            const size_t nAt = aOut.size();
            aOut.insert(aOut.end(), b.p, b.p + b.nSize);
            unsigned char* q = aOut.data() + nAt;
            const int nOy = static_cast<int>(q[16] | (q[17] << 8) | (q[18] << 16) | (static_cast<unsigned int>(q[19]) << 24)) + f.nLift;
            for (int k = 0; k < 4; ++k)
                q[16 + k] = static_cast<unsigned char>(static_cast<unsigned int>(nOy) >> (8 * k));
            if (pTable)
            {
                const size_t nEnd = b.nSize - 3;
                size_t r = 32;
                while (r < nEnd)
                {
                    const unsigned int c = q[r++];
                    if (c & 0x80)
                        continue;
                    for (unsigned int k = 0; k < c && r < nEnd; ++k, ++r)
                        q[r] = pTable[q[r]];
                }
            }
        }
    return true;
}

}  // namespace dkconv
