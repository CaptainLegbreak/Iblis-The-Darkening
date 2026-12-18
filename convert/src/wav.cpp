// A sound as 16-bit PCM at 22,050 Hz, the one format Diablo II plays: tools/d2_wav.py's conversion, with the parts of
// Python's wave module it relies on (reading the RIFF chunks, writing a plain 44-byte header), so the bytes match.
#include "convert.h"

#include <cstring>

namespace dkconv {

namespace {

const int kRate = 22050;

unsigned int U32(const unsigned char* p) { unsigned int v; std::memcpy(&v, p, 4); return v; }
unsigned short U16(const unsigned char* p) { unsigned short v; std::memcpy(&v, p, 2); return v; }

// Python's floor division by 2 (for the negative sums too)
int FloorHalf(int v) { return v >= 0 ? v / 2 : -((-v + 1) / 2); }

// Python's wave module reading: the channels, sample width, rate and the data chunk's frames, as wave.open().readframes
// gives them. false where it would raise (not a plain PCM WAVE): d2_wav.py then leaves the sound as it is.
bool ReadWave(const std::vector<unsigned char>& a, int& nChannels, int& nWidth, int& nRate, std::vector<unsigned char>& aData)
{
    if (a.size() < 12 || std::memcmp(a.data(), "RIFF", 4) || std::memcmp(a.data() + 8, "WAVE", 4))
        return false;
    // the sub-chunks are read inside the RIFF chunk: no further than its size says (or the file's end)
    const size_t nRiffEnd = std::min<size_t>(a.size(), 8 + static_cast<size_t>(U32(a.data() + 4)));
    size_t nAt = 12;
    bool bFmt = false;
    while (true)
    {
        if (nAt + 8 > nRiffEnd)   // no whole chunk header left: EOFError ends the search
            return false;
        const unsigned char* pName = a.data() + nAt;
        const size_t nSize = U32(a.data() + nAt + 4);
        const size_t nBody = nAt + 8;
        if (!std::memcmp(pName, "fmt ", 4))
        {
            if (nBody + 16 > nRiffEnd || nBody + 16 > nBody + nSize)
                return false;
            const unsigned short nTag = U16(a.data() + nBody);
            nChannels = U16(a.data() + nBody + 2);
            nRate = static_cast<int>(U32(a.data() + nBody + 4));
            const int nBits = U16(a.data() + nBody + 14);
            if (nTag != 1)
                return false;
            nWidth = (nBits + 7) / 8;
            if (!nWidth || !nChannels)
                return false;
            bFmt = true;
        }
        else if (!std::memcmp(pName, "data", 4))
        {
            if (!bFmt)
                return false;
            const size_t nFrameSize = static_cast<size_t>(nChannels) * nWidth;
            const size_t nWant = nSize / nFrameSize * nFrameSize;
            const size_t nEnd = std::min(nRiffEnd, nBody + nWant);
            aData.assign(a.begin() + nBody, a.begin() + std::max(nBody, nEnd));
            return true;
        }
        nAt = nBody + nSize + (nSize & 1);   // chunks are padded to even sizes
    }
}

}  // namespace

bool Wav16(const std::vector<unsigned char>& aIn, std::vector<unsigned char>& aOut)
{
    int nChannels = 0, nWidth = 0, nRate = 0;
    std::vector<unsigned char> aData;
    if (!ReadWave(aIn, nChannels, nWidth, nRate, aData) || (nWidth == 2 && nRate == kRate) || (nWidth != 1 && nWidth != 2))
    {
        aOut = aIn;   // left as it is
        return false;
    }
    std::vector<short> s;
    if (nWidth == 1)   // unsigned 8-bit: (b - 128) << 8
    {
        s.resize(aData.size());
        for (size_t i = 0; i < aData.size(); ++i)
            s[i] = static_cast<short>((aData[i] ^ 0x80) << 8);
    }
    else
    {
        s.resize(aData.size() / 2);
        std::memcpy(s.data(), aData.data(), s.size() * 2);
    }
    if (nRate != kRate)
    {
        const int ch = nChannels;
        std::vector<std::vector<int>> aFrames(ch);
        for (int c = 0; c < ch; ++c)
            for (size_t i = c; i < s.size(); i += ch)
                aFrames[c].push_back(s[i]);
        std::vector<std::vector<int>> aNew(ch);
        for (int c = 0; c < ch; ++c)
        {
            const std::vector<int>& f = aFrames[c];
            std::vector<int>& g = aNew[c];
            if (nRate * 2 == kRate)   // 11,025 Hz: each sample, then the midpoint to the next
                for (size_t i = 0; i < f.size(); ++i)
                {
                    g.push_back(f[i]);
                    g.push_back(FloorHalf(f[i] + f[std::min(i + 1, f.size() - 1)]));
                }
            else if (nRate == kRate * 2)   // 44,100 Hz: each pair's mean
            {
                for (size_t i = 0; i + 1 < f.size(); i += 2)
                    g.push_back(FloorHalf(f[i] + f[i + 1]));
            }
            else   // any other rate: the nearest sample at each 22,050 Hz step
            {
                const size_t n = aFrames[0].size() * kRate / nRate;
                for (size_t i = 0; i < n; ++i)
                    g.push_back(f.empty() ? 0 : f[std::min(f.size() - 1, i * static_cast<size_t>(nRate) / kRate)]);
            }
        }
        s.clear();
        for (size_t i = 0; i < aNew[0].size(); ++i)
            for (int c = 0; c < ch; ++c)
                s.push_back(static_cast<short>(aNew[c][i]));
    }
    // Python's wave writer: RIFF, the fmt chunk (16 bytes, PCM), the data chunk
    const unsigned int nData = static_cast<unsigned int>(s.size() * 2);
    aOut.resize(44 + nData);
    unsigned char* p = aOut.data();
    const auto Put32 = [&](size_t at, unsigned int v) { std::memcpy(p + at, &v, 4); };
    const auto Put16 = [&](size_t at, unsigned short v) { std::memcpy(p + at, &v, 2); };
    std::memcpy(p, "RIFF", 4);
    Put32(4, 36 + nData);
    std::memcpy(p + 8, "WAVEfmt ", 8);
    Put32(16, 16);
    Put16(20, 1);
    Put16(22, static_cast<unsigned short>(nChannels));
    Put32(24, kRate);
    Put32(28, static_cast<unsigned int>(nChannels) * kRate * 2);
    Put16(32, static_cast<unsigned short>(nChannels * 2));
    Put16(34, 16);
    std::memcpy(p + 36, "data", 4);
    Put32(40, nData);
    if (nData)
        std::memcpy(p + 44, s.data(), nData);
    return true;
}

}  // namespace dkconv
