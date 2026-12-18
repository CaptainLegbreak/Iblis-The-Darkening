// Diablo's and Hellfire's MPQ archives (format version 0), read for the converter (docs/CONVERTER.md). A port of
// tools/mpq.py and tools/blast.py (itself Mark Adler's blast.c, zlib licence): PKWARE implode, encrypted and
// key-adjusted files, single-unit files. One Mpq per thread: it keeps its own file handle.
#pragma once
#include <cstdio>
#include <string>
#include <vector>

namespace dkconv {

// PKWARE's "explode": the compressed bytes into out, stopping at nExpected bytes when nExpected > 0. false: corrupt.
bool Explode(const unsigned char* pData, size_t nSize, size_t nExpected, std::vector<unsigned char>& out);

class Mpq
{
public:
    ~Mpq();
    bool Open(const std::string& sPath, std::string& sError);
    bool Has(const char* szName) const;
    // the file's bytes; false and sError when it isn't there or can't be read
    bool Read(const char* szName, std::vector<unsigned char>& out, std::string& sError);

private:
    struct Hash { unsigned int nA, nB, nLocale, nBlock; };
    struct Block { unsigned int nPos, nPacked, nSize, nFlags; };
    int Find(const char* szName) const;
    bool Inflate(const unsigned char* p, size_t n, size_t nWant, unsigned int nFlags, std::vector<unsigned char>& out, std::string& sError);
    std::FILE* m_pFile = nullptr;
    long long m_nBase = 0;
    unsigned int m_nSector = 0;
    std::vector<Hash> m_aHashes;
    std::vector<Block> m_aBlocks;
};

unsigned int Crc32(const unsigned char* p, size_t n);

}  // namespace dkconv
