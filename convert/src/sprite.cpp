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
namespace {

// tools/object_pack.py's floor_row and floor_covers
int FloorRow(int r)
{
    return 0 <= r && r < 16 ? 2 * r + 2 : 16 <= r && r < 31 ? 62 - 2 * r : 0;
}

int FloorDiv(int a, int b)
{
    return a / b - ((a % b != 0) && ((a < 0) != (b < 0)) ? 1 : 0);
}

bool FloorCovers(int x, int r)
{
    for (int nRow = 0; nRow < 8; ++nRow)
    {
        const int nHalf = FloorRow(r + 16 * nRow);
        if (!nHalf)
            continue;
        const int nCentre = 32 * (nRow & 1);
        const int n = FloorDiv(x - nCentre + 32, 64);
        const int d = x - nCentre - 64 * n;
        if (!(-nHalf <= d && d < nHalf))
            continue;
        if (nRow || n > 0)
            return true;
    }
    return false;
}

// tools/object_pack.py's cut_floor: a block (header, rows, terminator) without what later floors cover
Bytes CutFloor(const Bytes& b, int nCorner)
{
    const int nOx = static_cast<int>(U32(b, 12)), nOy = static_cast<int>(U32(b, 16));
    const size_t nLength = U32(b, 28);
    std::vector<std::vector<short>> aRows(1);
    for (size_t q = 32; q < 32 + nLength;)
    {
        const unsigned int c = b[q++];
        if (c == 0x80)
            aRows.emplace_back();
        else if (c & 0x80)
            aRows.back().insert(aRows.back().end(), c & 0x7F, kNone);
        else
        {
            for (unsigned int k = 0; k < c && q < 32 + nLength; ++k)
                aRows.back().push_back(b[q++]);
        }
    }
    aRows.pop_back();   // what follows the last row's end
    Bytes aBody;
    for (size_t n = 0; n < aRows.size(); ++n)
    {
        std::vector<short>& row = aRows[n];
        const int r = static_cast<int>(n) + nCorner - nOy;
        for (size_t x = 0; x < row.size(); ++x)
            if (row[x] != kNone && FloorCovers(nOx + static_cast<int>(x), r))
                row[x] = kNone;
        size_t x = 0;
        while (x < row.size())
        {
            size_t y = x;
            while (y < row.size() && y - x < 127 && (row[y] == kNone) == (row[x] == kNone))
                ++y;
            if (row[x] != kNone)
            {
                aBody.push_back(static_cast<unsigned char>(y - x));
                for (size_t i = x; i < y; ++i)
                    aBody.push_back(static_cast<unsigned char>(row[i]));
            }
            else
            {
                bool bMore = false;
                for (size_t i = y; i < row.size() && !bMore; ++i)
                    bMore = row[i] != kNone;
                if (bMore)
                    aBody.push_back(static_cast<unsigned char>(0x80 | (y - x)));
            }
            x = y;
        }
        aBody.push_back(0x80);
    }
    Bytes aOut(b.begin(), b.begin() + 28);
    Put32(aOut, static_cast<int>(aBody.size()));
    aOut.insert(aOut.end(), aBody.begin(), aBody.end());
    aOut.insert(aOut.end(), b.begin() + 32 + nLength, b.end());
    return aOut;
}

// dc6.read of one block (flip 0): its frame and offsets
void DecodeBlock(const unsigned char* p, size_t nSize, Cut& c)
{
    const Bytes aHead(p, p + 32);
    c.f.nWidth = static_cast<int>(U32(aHead, 4));
    c.f.nHeight = static_cast<int>(U32(aHead, 8));
    c.nOx = static_cast<int>(U32(aHead, 12));
    c.nOy = static_cast<int>(U32(aHead, 16));
    c.f.aPixels.assign(static_cast<size_t>(c.f.nWidth) * c.f.nHeight, kNone);
    const unsigned char* q = p + 32;
    const unsigned char* pEnd = p + 32 + std::min<size_t>(U32(aHead, 28), nSize - 32);
    const bool bFlip = U32(aHead, 0) != 0;   // dc6.read: flip, rows top first
    int y = bFlip ? 0 : c.f.nHeight - 1, x = 0;
    while (q < pEnd && y >= 0 && y < c.f.nHeight)
    {
        const unsigned int v = *q++;
        if (v == 0x80)
        {
            y += bFlip ? 1 : -1;
            x = 0;
        }
        else if (v & 0x80)
            x += v & 0x7F;
        else
            for (unsigned int k = 0; k < v && q < pEnd; ++k, ++x)
            {
                const unsigned char cColour = *q++;
                if (x < c.f.nWidth)
                    c.f.aPixels[static_cast<size_t>(y) * c.f.nWidth + x] = cColour;
            }
    }
}

// tools/missile_pack.py's fit_frames on a whole DC6, written again
bool FitDc6(Bytes& a, int nMost, std::string& sError)
{
    std::vector<Block> aBlocks;
    if (!Dc6Blocks(a, aBlocks, sError))
        return false;
    const size_t nDirs = U32(a, 16), nFrames = U32(a, 20);
    std::vector<std::vector<Cut>> aDirs(nDirs);
    for (size_t d = 0; d < nDirs; ++d)
        for (size_t i = 0; i < nFrames; ++i)
        {
            Cut c;
            DecodeBlock(aBlocks[d * nFrames + i].p, aBlocks[d * nFrames + i].nSize, c);
            const int w = c.f.nWidth, h = c.f.nHeight;
            if (w > nMost)
            {
                int nLeft = -1, nRight = -1;
                for (int x = 0; x < w; ++x)
                    for (int y = 0; y < h; ++y)
                        if (c.f.At(x, y) != kNone)
                        {
                            if (nLeft < 0)
                                nLeft = x;
                            nRight = x + 1;
                            break;
                        }
                if (nLeft < 0)
                {
                    nLeft = 0;
                    nRight = 1;
                }
                if (nRight - nLeft > nMost)
                {
                    const int nCut = nRight - nLeft - nMost;
                    nLeft += nCut / 2;
                    nRight -= nCut - nCut / 2;
                }
                Frame f;
                f.nWidth = nRight - nLeft;
                f.nHeight = h;
                f.aPixels.resize(static_cast<size_t>(f.nWidth) * h);
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < f.nWidth; ++x)
                        f.aPixels[static_cast<size_t>(y) * f.nWidth + x] = c.f.At(nLeft + x, y);
                c.f = std::move(f);
                c.nOx += nLeft;
            }
            aDirs[d].push_back(std::move(c));
        }
    WriteDc6(aDirs, a);
    return true;
}

}  // namespace

bool AssembleDc6(const std::vector<Bytes>& aSprites, const unsigned char* pTable,
                 const std::vector<std::vector<MapFrame>>& aMap, Bytes& aOut, std::string& sError, int nCut, int nFit)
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
    std::vector<Bytes> aMade;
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
            const Block& b = aBlocks[f.nInput][f.nFrame];
            Bytes aBlock(b.p, b.p + b.nSize);
            const int nOy = static_cast<int>(U32(aBlock, 16)) + f.nLift;
            for (int k = 0; k < 4; ++k)
                aBlock[16 + k] = static_cast<unsigned char>(static_cast<unsigned int>(nOy) >> (8 * k));
            if (nCut != kNoCut)
                aBlock = CutFloor(aBlock, nCut);
            if (pTable)
            {
                // only the runs' colour bytes (player_sprites.remap_block)
                const size_t nEnd = aBlock.size() - 3;
                size_t r = 32;
                while (r < nEnd)
                {
                    const unsigned int c = aBlock[r++];
                    if (c & 0x80)
                        continue;
                    for (unsigned int k = 0; k < c && r < nEnd; ++k, ++r)
                        aBlock[r] = pTable[aBlock[r]];
                }
            }
            aMade.push_back(std::move(aBlock));
        }
    }
    aOut.clear();
    Put32(aOut, 6);
    Put32(aOut, 1);
    Put32(aOut, 0);
    aOut.insert(aOut.end(), 4, 0xEE);
    Put32(aOut, static_cast<int>(aMap.size()));
    Put32(aOut, static_cast<int>(nFrames));
    size_t nPos = aOut.size() + 4 * aMade.size();
    for (const Bytes& b : aMade)
    {
        Put32(aOut, static_cast<int>(nPos));
        nPos += b.size();
    }
    for (const Bytes& b : aMade)
        aOut.insert(aOut.end(), b.begin(), b.end());
    return nFit ? FitDc6(aOut, nFit, sError) : true;
}

}  // namespace dkconv

namespace dkconv {

// tools/convert_derived.py's pad_frames: converted frames set on larger canvases, recoloured, as dc6.write writes them
bool PadDc6(const std::vector<Bytes>& aSprites, const unsigned char* pTable, const std::vector<std::vector<PadFrame>>& aPad,
            Bytes& aOut, std::string& sError)
{
    std::vector<std::vector<Block>> aBlocks(aSprites.size());
    for (size_t i = 0; i < aSprites.size(); ++i)
        if (!Dc6Blocks(aSprites[i], aBlocks[i], sError))
            return false;
    std::vector<std::vector<Cut>> aDirs;
    for (const auto& d : aPad)
    {
        aDirs.emplace_back();
        for (const PadFrame& f : d)
        {
            if (f.nInput >= aBlocks.size() || f.nFrame >= aBlocks[f.nInput].size())
            {
                sError = "a pad naming a frame the sprite hasn't";
                return false;
            }
            const Block& b = aBlocks[f.nInput][f.nFrame];
            const Bytes aHead(b.p, b.p + 32);
            const int w = static_cast<int>(U32(aHead, 4)), h = static_cast<int>(U32(aHead, 8));
            if (U32(aHead, 0) != 0 || w < 0 || h < 0 || f.nX < 0 || f.nY < 0 || f.nX + w > f.nWidth ||
                f.nY + h > f.nHeight || f.nWidth > 4096 || f.nHeight > 4096)
            {
                sError = "a pad that doesn't fit its frame";
                return false;
            }
            Cut c;
            c.f.nWidth = f.nWidth;
            c.f.nHeight = f.nHeight;
            c.f.aPixels.assign(static_cast<size_t>(f.nWidth) * f.nHeight, kNone);
            c.nOx = f.nOx;
            c.nOy = f.nOy;
            // dc6.read: rows bottom first, 0x80 ends a row, 0x81-0xFF skips, 1-0x7F that many colours
            const unsigned char* q = b.p + 32;
            const unsigned char* pEnd = b.p + b.nSize - 3;
            int y = h - 1, x = 0;
            while (q < pEnd && y >= 0)
            {
                const unsigned int v = *q++;
                if (v == 0x80)
                {
                    --y;
                    x = 0;
                }
                else if (v & 0x80)
                    x += v & 0x7F;
                else
                {
                    for (unsigned int k = 0; k < v && q < pEnd; ++k, ++x)
                    {
                        const unsigned char cColour = *q++;
                        if (x < w)
                            c.f.aPixels[static_cast<size_t>(f.nY + y) * f.nWidth + f.nX + x] = pTable ? pTable[cColour] : cColour;
                    }
                }
            }
            aDirs.back().push_back(std::move(c));
        }
    }
    if (aDirs.empty())
    {
        sError = "a pad with no directions";
        return false;
    }
    WriteDc6(aDirs, aOut);
    return true;
}

}  // namespace dkconv

namespace dkconv {

namespace {

// tools/d1gfx.py's decode_piece: one 32 x 32 piece of a level CEL, by the encoding its MIN entry gives
bool DecodePiece(const Bytes& f, int nKind, short aOut[32][32])
{
    for (int y = 0; y < 32; ++y)
        for (int x = 0; x < 32; ++x)
            aOut[y][x] = kNone;
    size_t p = 0;
    const auto At = [&](size_t i) -> int { return i < f.size() ? f[i] : -1; };
    if (nKind == 0)
    {
        for (int r = 0; r < 32; ++r)
        {
            for (int x = 0; x < 32; ++x)
            {
                const int c = At(p + x);
                if (c < 0)
                    return false;
                aOut[31 - r][x] = static_cast<short>(c);
            }
            p += 32;
        }
        return true;
    }
    if (nKind == 1)
    {
        int y = 31, x = 0;
        while (y >= 0 && p < f.size())
        {
            const int n = f[p++];
            if (n < 128)
            {
                for (int k = 0; k < n; ++k)
                {
                    const int c = At(p + k);
                    if (c < 0 || x + k >= 32)
                        return false;
                    aOut[y][x + k] = static_cast<short>(c);
                }
                p += n;
                x += n;
            }
            else
                x += 256 - n;
            if (x >= 32)
            {
                x = 0;
                --y;
            }
        }
        return true;
    }
    if (nKind > 5)
        return false;
    const bool bLeft = nKind == 2 || nKind == 4;
    const int nTriRows = nKind == 2 || nKind == 3 ? 31 : 16;
    for (int i = 0; i < nTriRows; ++i)
    {
        const int w = i < 16 ? 2 * (i + 1) : 2 * (31 - i);
        const int y = 31 - i;
        if (bLeft && i % 2 == 0)
            p += 2;
        const int x0 = bLeft ? 32 - w : 0;
        for (int k = 0; k < w; ++k)
        {
            const int c = At(p + k);
            if (c < 0)
                return false;
            aOut[y][x0 + k] = static_cast<short>(c);
        }
        p += w;
        if (!bLeft && i % 2 == 0)
            p += 2;
    }
    if (nKind == 4 || nKind == 5)
        for (int r = 0; r < 16; ++r)
        {
            for (int x = 0; x < 32; ++x)
            {
                const int c = At(p + x);
                if (c < 0)
                    return false;
                aOut[15 - r][x] = static_cast<short>(c);
            }
            p += 32;
        }
    return true;
}

// tools/d1_levels.py's crop: the part cropped to its pixels, its centre on the anchor, its bottom nBottom above it
void CropTile(const std::vector<short>& aImage, int w, int nFrom, int h, int nBottom, Cut& c)
{
    Frame f;
    f.nWidth = w;
    f.nHeight = h;
    f.aPixels.assign(aImage.begin() + static_cast<size_t>(nFrom) * w, aImage.begin() + static_cast<size_t>(nFrom + h) * w);
    int y0 = -1, y1 = -1, x0 = w, x1 = -1;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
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
        c.f.nWidth = c.f.nHeight = 1;
        c.f.aPixels.assign(1, kNone);
        c.nOx = c.nOy = 0;
        return;
    }
    c.f.nWidth = x1 - x0;
    c.f.nHeight = y1 - y0;
    c.f.aPixels.resize(static_cast<size_t>(c.f.nWidth) * c.f.nHeight);
    for (int y = 0; y < c.f.nHeight; ++y)
        for (int x = 0; x < c.f.nWidth; ++x)
            c.f.aPixels[static_cast<size_t>(y) * c.f.nWidth + x] = f.At(x0 + x, y0 + y);
    c.nOx = x0 - w / 2;
    c.nOy = -nBottom - (h - y1);
}

}  // namespace

// tools/d1_levels.py's tile_sheets: a tileset's pillars (MIN, nBlocks entries each) drawn from its CEL, one frame a
// pillar, their floors (bUpper false: the bottom 32 rows) or what stands on them
bool TileSheet(const Bytes& aCel, const Bytes& aMin, int nBlocks, bool bUpper, Bytes& aOut, std::string& sError)
{
    if (nBlocks <= 0 || nBlocks % 2 || aCel.size() < 4)
    {
        sError = "a tileset this can't read";
        return false;
    }
    const unsigned int nFrames = U32(aCel, 0);
    if (4 + 4ull * (nFrames + 1) > aCel.size())
    {
        sError = "a level CEL past its end";
        return false;
    }
    const size_t nEntries = aMin.size() / 2;
    const int h = nBlocks / 2 * 32;
    std::vector<std::vector<Cut>> aDirs(1);
    std::vector<std::vector<short>> aPieces;   // by entry, decoded once
    std::vector<int> aPieceOf(0x10000, -1);
    for (size_t nBase = 0; nBlocks <= static_cast<int>(nEntries) && nBase + nBlocks <= nEntries; nBase += nBlocks)
    {
        std::vector<short> aImage(static_cast<size_t>(64) * h, kNone);
        for (int k = 0; k < nBlocks; ++k)
        {
            const unsigned int e = U16(aMin, 2 * (nBase + k));
            if (!(e & 0xFFF))
                continue;
            if (aPieceOf[e] < 0)
            {
                const unsigned int nFrame = e & 0xFFF;
                if (nFrame > nFrames)
                {
                    sError = "a pillar naming a piece the CEL hasn't";
                    return false;
                }
                const Bytes f = Slice(aCel, U32(aCel, 4 * nFrame), U32(aCel, 4 * nFrame + 4));
                short aPiece[32][32];
                if (!DecodePiece(f, (e >> 12) & 7, aPiece))
                {
                    sError = "a level CEL piece that ends early";
                    return false;
                }
                aPieceOf[e] = static_cast<int>(aPieces.size());
                aPieces.emplace_back(&aPiece[0][0], &aPiece[0][0] + 32 * 32);
            }
            const std::vector<short>& pc = aPieces[aPieceOf[e]];
            const int r = k / 2, c = k % 2;
            for (int y = 0; y < 32; ++y)
                for (int x = 0; x < 32; ++x)
                    if (pc[y * 32 + x] != kNone)
                        aImage[static_cast<size_t>(r * 32 + y) * 64 + c * 32 + x] = pc[y * 32 + x];
        }
        Cut c;
        if (bUpper)
            CropTile(aImage, 64, 0, h - 32, 32, c);
        else
            CropTile(aImage, 64, h - 32, 32, 0, c);
        aDirs[0].push_back(std::move(c));
    }
    if (aDirs[0].empty())
    {
        sError = "a tileset with no pillars";
        return false;
    }
    WriteDc6(aDirs, aOut);
    return true;
}

// tools/monster_fades.py's reverse_dc6: each direction's frame pointers turned round
void ReverseDc6(Bytes& a)
{
    if (a.size() < 24)
        return;
    const size_t nDirs = U32(a, 16), nFrames = U32(a, 20);
    if (24 + 4 * nDirs * nFrames > a.size())
        return;
    for (size_t d = 0; d < nDirs; ++d)
        for (size_t i = 0; i < nFrames / 2; ++i)
            for (int k = 0; k < 4; ++k)
                std::swap(a[24 + 4 * (d * nFrames + i) + k], a[24 + 4 * (d * nFrames + nFrames - 1 - i) + k]);
}

}  // namespace dkconv

namespace dkconv {

// tools/convert_derived.py's scaled_frames: frames of the inputs made another size (the nearest pixel) and recoloured,
// one direction, offsets 0, 0
bool ScaleDc6(const std::vector<Bytes>& aInputs, const std::vector<ScaleFrame>& aFrames, Bytes& aOut, std::string& sError)
{
    std::vector<std::vector<Block>> aBlocks(aInputs.size());
    for (size_t i = 0; i < aInputs.size(); ++i)
        if (!Dc6Blocks(aInputs[i], aBlocks[i], sError))
            return false;
    std::vector<std::vector<Cut>> aDirs(1);
    for (const ScaleFrame& f : aFrames)
    {
        if (f.nInput >= aBlocks.size() || f.nFrame >= aBlocks[f.nInput].size() || f.nWidth <= 0 || f.nHeight <= 0 ||
            f.nWidth > 4096 || f.nHeight > 4096)
        {
            sError = "a scaled frame the inputs haven't";
            return false;
        }
        Cut src;
        DecodeBlock(aBlocks[f.nInput][f.nFrame].p, aBlocks[f.nInput][f.nFrame].nSize, src);
        if (src.f.nWidth <= 0 || src.f.nHeight <= 0)
        {
            sError = "a scaled frame with no pixels";
            return false;
        }
        Cut c;
        c.f.nWidth = f.nWidth;
        c.f.nHeight = f.nHeight;
        c.f.aPixels.resize(static_cast<size_t>(f.nWidth) * f.nHeight);
        for (int y = 0; y < f.nHeight; ++y)
            for (int x = 0; x < f.nWidth; ++x)
            {
                const short v = src.f.At(x * src.f.nWidth / f.nWidth, y * src.f.nHeight / f.nHeight);
                c.f.aPixels[static_cast<size_t>(y) * f.nWidth + x] = v == kNone || !f.pTable ? v : f.pTable[v];
            }
        aDirs[0].push_back(std::move(c));
    }
    WriteDc6(aDirs, aOut);
    return true;
}

}  // namespace dkconv
