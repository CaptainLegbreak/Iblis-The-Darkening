// Diablo's MPQ archives and PKWARE's explode (mpq.h): ports of tools/mpq.py and tools/blast.py.
#include "mpq.h"

#include <algorithm>
#include <cctype>
#include <cstring>

#if !defined(_MSC_VER)
#define _fseeki64 fseeko
#endif

namespace dkconv {

// ---- PKWARE explode (tools/blast.py, from Mark Adler's blast.c) ----

namespace {

const int kMaxBits = 13;

struct Huffman
{
    short aCount[kMaxBits + 1] = {};
    std::vector<short> aSymbol;
};

Huffman Construct(const unsigned char* pRep, int nRep)
{
    std::vector<int> aLength;
    for (int i = 0; i < nRep; ++i)
        aLength.insert(aLength.end(), (pRep[i] >> 4) + 1, pRep[i] & 15);
    Huffman h;
    for (int n : aLength)
        ++h.aCount[n];
    int aOffs[kMaxBits + 2] = {};
    for (int n = 1; n < kMaxBits; ++n)
        aOffs[n + 1] = aOffs[n] + h.aCount[n];
    h.aSymbol.assign(aLength.size(), 0);
    for (size_t s = 0; s < aLength.size(); ++s)
        if (aLength[s])
            h.aSymbol[aOffs[aLength[s]]++] = static_cast<short>(s);
    return h;
}

const unsigned char kLitLen[] = {
    11, 124, 8, 7, 28, 7, 188, 13, 76, 4, 10, 8, 12, 10, 12, 10, 8, 23, 8,
    9, 7, 6, 7, 8, 7, 6, 55, 8, 23, 24, 12, 11, 7, 9, 11, 12, 6, 7, 22, 5,
    7, 24, 6, 11, 9, 6, 7, 22, 7, 11, 38, 7, 9, 8, 25, 11, 8, 11, 9, 12,
    8, 12, 5, 38, 5, 38, 5, 11, 7, 5, 6, 21, 6, 10, 53, 8, 7, 24, 10, 27,
    44, 253, 253, 253, 252, 252, 252, 13, 12, 45, 12, 45, 12, 61, 12, 45,
    44, 173};
const unsigned char kLenLen[] = {2, 35, 36, 53, 38, 23};
const unsigned char kDistLen[] = {2, 20, 53, 230, 247, 151, 248};
const short kBase[16] = {3, 2, 4, 5, 6, 7, 8, 9, 10, 12, 16, 24, 40, 72, 136, 264};
const char kExtra[16] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8};

const Huffman& LitCode() { static const Huffman h = Construct(kLitLen, sizeof(kLitLen)); return h; }
const Huffman& LenCode() { static const Huffman h = Construct(kLenLen, sizeof(kLenLen)); return h; }
const Huffman& DistCode() { static const Huffman h = Construct(kDistLen, sizeof(kDistLen)); return h; }

struct Bits
{
    const unsigned char* p;
    size_t n, nPos = 0;
    unsigned int nBuf = 0;
    int nCnt = 0;
    bool bError = false;
    int Get(int nNeed)
    {
        while (nCnt < nNeed)
        {
            if (nPos >= n)
            {
                bError = true;
                return 0;
            }
            nBuf |= static_cast<unsigned int>(p[nPos++]) << nCnt;
            nCnt += 8;
        }
        const int v = static_cast<int>(nBuf & ((1u << nNeed) - 1));
        nBuf >>= nNeed;
        nCnt -= nNeed;
        return v;
    }
    int Decode(const Huffman& h)
    {
        int nCode = 0, nFirst = 0, nIndex = 0;
        for (int len = 1; len <= kMaxBits; ++len)
        {
            nCode |= Get(1) ^ 1;   // codes are stored bit-inverted
            if (bError)
                return 0;
            const int c = h.aCount[len];
            if (nCode - c < nFirst)
                return h.aSymbol[nIndex + (nCode - nFirst)];
            nIndex += c;
            nFirst = (nFirst + c) << 1;
            nCode <<= 1;
        }
        bError = true;
        return 0;
    }
};

}  // namespace

bool Explode(const unsigned char* pData, size_t nSize, size_t nExpected, std::vector<unsigned char>& out)
{
    Bits s{pData, nSize};
    const int nLit = s.Get(8);
    const int nDict = s.Get(8);
    if (s.bError || nLit > 1 || nDict < 4 || nDict > 6)
        return false;
    const size_t nStart = out.size();
    for (;;)
    {
        if (s.Get(1))
        {
            const int sym = s.Decode(LenCode());
            const int nExtra = s.Get(kExtra[sym]);
            const int nLen = kBase[sym] + nExtra;
            if (s.bError)
                return false;
            if (nLen == 519)   // the end-of-stream code
                break;
            const int nShift = nLen == 2 ? 2 : nDict;
            // the distance's code, then its low bits, in that order (one expression wouldn't fix the order)
            const size_t nHigh = static_cast<size_t>(s.Decode(DistCode()));
            const size_t nLow = static_cast<size_t>(s.Get(nShift));
            const size_t nDist = (nHigh << nShift) + nLow + 1;
            if (s.bError || nDist > out.size() - nStart)
                return false;
            const size_t nFrom = out.size() - nDist;
            for (int i = 0; i < nLen; ++i)   // copies may overlap their own output
                out.push_back(out[nFrom + i]);
        }
        else
        {
            const int v = nLit ? s.Decode(LitCode()) : s.Get(8);
            if (s.bError)
                return false;
            out.push_back(static_cast<unsigned char>(v));
        }
        if (nExpected && out.size() - nStart >= nExpected)
            break;
    }
    return true;
}

// ---- MPQ (tools/mpq.py) ----

namespace {

const unsigned int kImplode = 0x00000100, kCompress = 0x00000200, kEncrypted = 0x00010000, kFixKey = 0x00020000,
                   kSingleUnit = 0x01000000, kExists = 0x80000000;

struct CryptTableData
{
    unsigned int a[0x500];
    CryptTableData()
    {
        unsigned int nSeed = 0x00100001;
        for (int i = 0; i < 0x100; ++i)
            for (int j = 0; j < 5; ++j)
            {
                nSeed = (nSeed * 125 + 3) % 0x2AAAAB;
                const unsigned int nHi = (nSeed & 0xFFFF) << 16;
                nSeed = (nSeed * 125 + 3) % 0x2AAAAB;
                a[i + j * 0x100] = nHi | (nSeed & 0xFFFF);
            }
    }
};

const unsigned int* CryptTable()
{
    static const CryptTableData tTable;   // made once, safely across threads
    return tTable.a;
}

unsigned int HashString(const char* szName, int nKind)
{
    const unsigned int* pCrypt = CryptTable();
    unsigned int s1 = 0x7FED7FED, s2 = 0xEEEEEEEE;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(szName); *p; ++p)
    {
        unsigned int ch = *p == '/' ? '\\' : std::toupper(*p);
        s1 = pCrypt[nKind * 0x100 + ch] ^ (s1 + s2);
        s2 = ch + s1 + s2 + (s2 << 5) + 3;
    }
    return s1;
}

void Decrypt(unsigned char* p, size_t n, unsigned int nKey)
{
    const unsigned int* pCrypt = CryptTable();
    unsigned int nSeed = 0xEEEEEEEE;
    for (size_t i = 0; i + 4 <= n; i += 4)
    {
        unsigned int w;
        std::memcpy(&w, p + i, 4);
        nSeed += pCrypt[0x400 + (nKey & 0xFF)];
        const unsigned int v = w ^ (nKey + nSeed);
        std::memcpy(p + i, &v, 4);
        nKey = ((~nKey << 0x15) + 0x11111111) | (nKey >> 0x0B);
        nSeed = v + nSeed + (nSeed << 5) + 3;
    }
}

}  // namespace

Mpq::~Mpq()
{
    if (m_pFile)
        std::fclose(m_pFile);
}

bool Mpq::Open(const std::string& sPath, std::string& sError)
{
    m_pFile = std::fopen(sPath.c_str(), "rb");
    if (!m_pFile)
    {
        sError = sPath + ": can't be opened";
        return false;
    }
    unsigned char aHeader[32];
    for (long long nAt = 0;; nAt += 512)
    {
        if (_fseeki64(m_pFile, nAt, SEEK_SET) || std::fread(aHeader, 1, 32, m_pFile) != 32)
        {
            sError = sPath + ": no MPQ header";
            return false;
        }
        if (!std::memcmp(aHeader, "MPQ\x1a", 4))
        {
            m_nBase = nAt;
            break;
        }
    }
    unsigned short nShift;
    unsigned int nHashPos, nBlockPos, nHashes, nBlocks;
    std::memcpy(&nShift, aHeader + 14, 2);
    std::memcpy(&nHashPos, aHeader + 16, 4);
    std::memcpy(&nBlockPos, aHeader + 20, 4);
    std::memcpy(&nHashes, aHeader + 24, 4);
    std::memcpy(&nBlocks, aHeader + 28, 4);
    m_nSector = 512u << nShift;
    const auto Table = [&](unsigned int nPos, unsigned int nCount, const char* szKey, void* pOut) {
        std::vector<unsigned char> a(static_cast<size_t>(nCount) * 16);
        if (_fseeki64(m_pFile, m_nBase + nPos, SEEK_SET) || std::fread(a.data(), 1, a.size(), m_pFile) != a.size())
            return false;
        Decrypt(a.data(), a.size(), HashString(szKey, 3));
        std::memcpy(pOut, a.data(), a.size());
        return true;
    };
    m_aHashes.resize(nHashes);
    m_aBlocks.resize(nBlocks);
    if (!Table(nHashPos, nHashes, "(hash table)", m_aHashes.data()) || !Table(nBlockPos, nBlocks, "(block table)", m_aBlocks.data()))
    {
        sError = sPath + ": its tables can't be read";
        return false;
    }
    return true;
}

int Mpq::Find(const char* szName) const
{
    if (m_aHashes.empty())
        return -1;
    const unsigned int h0 = HashString(szName, 0), h1 = HashString(szName, 1), h2 = HashString(szName, 2);
    const size_t n = m_aHashes.size();
    size_t i = h0 % n;
    for (size_t k = 0; k < n; ++k, i = (i + 1) % n)
    {
        const Hash& h = m_aHashes[i];
        if (h.nBlock == 0xFFFFFFFF)   // an empty slot ends the chain
            return -1;
        if (h.nA == h1 && h.nB == h2 && h.nBlock != 0xFFFFFFFE)
            return static_cast<int>(h.nBlock);
    }
    return -1;
}

bool Mpq::Has(const char* szName) const
{
    return Find(szName) >= 0;
}

bool Mpq::Inflate(const unsigned char* p, size_t n, size_t nWant, unsigned int nFlags, std::vector<unsigned char>& out, std::string& sError)
{
    if (n >= nWant)
    {
        out.insert(out.end(), p, p + nWant);
        return true;
    }
    bool bOk = false;
    if (nFlags & kImplode)
        bOk = Explode(p, n, nWant, out);
    else if ((nFlags & kCompress) && n && p[0] == 0x08)
        bOk = Explode(p + 1, n - 1, nWant, out);
    else
    {
        sError = "a compression the converter doesn't read";
        return false;
    }
    if (!bOk)
        sError = "corrupt compressed data";
    return bOk;
}

bool Mpq::Read(const char* szName, std::vector<unsigned char>& out, std::string& sError)
{
    out.clear();
    const int nBlock = Find(szName);
    if (nBlock < 0 || nBlock >= static_cast<int>(m_aBlocks.size()) || !(m_aBlocks[nBlock].nFlags & kExists))
    {
        sError = std::string(szName) + ": not in the archive";
        return false;
    }
    const Block& b = m_aBlocks[nBlock];
    std::vector<unsigned char> aRaw(b.nPacked);
    if (_fseeki64(m_pFile, m_nBase + b.nPos, SEEK_SET) || std::fread(aRaw.data(), 1, aRaw.size(), m_pFile) != aRaw.size())
    {
        sError = std::string(szName) + ": can't be read";
        return false;
    }
    unsigned int nKey = 0;
    const bool bKey = (b.nFlags & kEncrypted) != 0;
    if (bKey)
    {
        const char* szBase = szName;
        for (const char* q = szName; *q; ++q)
            if (*q == '\\' || *q == '/')
                szBase = q + 1;
        nKey = HashString(szBase, 3);
        if (b.nFlags & kFixKey)
            nKey = (nKey + b.nPos) ^ b.nSize;
    }
    if (b.nFlags & kSingleUnit)
    {
        if (bKey)
            Decrypt(aRaw.data(), aRaw.size(), nKey);
        if (!Inflate(aRaw.data(), aRaw.size(), b.nSize, b.nFlags, out, sError))
        {
            sError = std::string(szName) + ": " + sError;
            return false;
        }
        return true;
    }
    if (!(b.nFlags & (kImplode | kCompress)))
    {
        for (size_t nOff = 0, i = 0; nOff < aRaw.size(); nOff += m_nSector, ++i)
        {
            const size_t nLen = std::min<size_t>(m_nSector, aRaw.size() - nOff);
            if (bKey)
                Decrypt(aRaw.data() + nOff, nLen, nKey + static_cast<unsigned int>(i));
        }
        out.assign(aRaw.begin(), aRaw.begin() + std::min<size_t>(aRaw.size(), b.nSize));
        return true;
    }
    const size_t nSectors = (static_cast<size_t>(b.nSize) + m_nSector - 1) / m_nSector;
    if ((nSectors + 1) * 4 > aRaw.size())
    {
        sError = std::string(szName) + ": its sector table is cut short";
        return false;
    }
    std::vector<unsigned int> aOffsets(nSectors + 1);
    std::memcpy(aOffsets.data(), aRaw.data(), aOffsets.size() * 4);
    if (bKey)
        Decrypt(reinterpret_cast<unsigned char*>(aOffsets.data()), aOffsets.size() * 4, nKey - 1);
    out.reserve(b.nSize);
    for (size_t i = 0; i < nSectors; ++i)
    {
        const unsigned int nFrom = aOffsets[i], nTo = aOffsets[i + 1];
        if (nFrom > nTo || nTo > aRaw.size())
        {
            sError = std::string(szName) + ": a sector lies outside the file";
            return false;
        }
        unsigned char* pChunk = aRaw.data() + nFrom;
        if (bKey)
            Decrypt(pChunk, nTo - nFrom, nKey + static_cast<unsigned int>(i));
        const size_t nWant = std::min<size_t>(m_nSector, b.nSize - i * m_nSector);
        if (!Inflate(pChunk, nTo - nFrom, nWant, b.nFlags, out, sError))
        {
            sError = std::string(szName) + ": " + sError;
            return false;
        }
    }
    return true;
}

struct CrcTableData
{
    unsigned int a[256];
    CrcTableData()
    {
        for (unsigned int i = 0; i < 256; ++i)
        {
            unsigned int c = i;
            for (int k = 0; k < 8; ++k)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            a[i] = c;
        }
    }
};

unsigned int Crc32(const unsigned char* p, size_t n)
{
    static const CrcTableData tTable;
    const unsigned int* aTable = tTable.a;
    unsigned int c = 0xFFFFFFFFu;
    for (size_t i = 0; i < n; ++i)
        c = aTable[(c ^ p[i]) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}

}  // namespace dkconv
