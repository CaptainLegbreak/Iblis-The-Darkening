// The Darkening's converter (docs/CONVERTER.md): Iblis Engine calls IblisModConvert once, at the first start with the
// mod (Iblis-Engine engine/include/IblisModApi.h, IblisConvertHost), and it makes every file mod/convert/recipe.txt
// lists from the player's own Diablo and Hellfire archives, checking each against mod/convert/expected.txt.
#include "convert.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <thread>

#include "IblisModApi.h"

namespace dkconv {

namespace {

// One line of the recipe: the operation, the file it makes, its inputs (an archive and the file in it; several,
// '|'-separated in both fields, for an operation on several files) and its settings (name=value fields after them)
struct Task
{
    std::string sOp, sOut;
    std::vector<std::string> aArchives, aIns;
    std::map<std::string, std::string> aSettings;
    int Setting(const char* szName) const
    {
        const auto it = aSettings.find(szName);
        return it == aSettings.end() ? 0 : std::atoi(it->second.c_str());
    }
};

std::vector<std::string> Split(const std::string& s, char c)
{
    std::vector<std::string> aOut(1);
    for (char x : s)
        if (x == c)
            aOut.emplace_back();
        else
            aOut.back() += x;
    return aOut;
}

struct Expected
{
    unsigned int nSize = 0, nCrc = 0;
};

std::vector<std::vector<std::string>> Lines(const char* p, size_t n)
{
    std::vector<std::vector<std::string>> aOut;
    std::string sLine;
    for (size_t i = 0; i <= n; ++i)
    {
        if (i == n || p[i] == '\n')
        {
            if (!sLine.empty() && sLine.back() == '\r')
                sLine.pop_back();
            if (!sLine.empty() && sLine[0] != '#')
            {
                std::vector<std::string> aFields(1);
                for (char c : sLine)
                {
                    if (c == '\t')
                        aFields.emplace_back();
                    else
                        aFields.back() += c;
                }
                aOut.push_back(aFields);
            }
            sLine.clear();
        }
        else
            sLine += p[i];
    }
    return aOut;
}

std::string Lower(std::string s)
{
    for (char& c : s)
        c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    return s;
}

}  // namespace

// dc6map (tools/convert_derived.py): the sprites converted, the frames the map names taken out of them, raised and
// recoloured
bool MakeMapped(const Task& t, const std::vector<Mpq*>& aArchives, std::vector<unsigned char>& aOut, std::string& sError)
{
    const size_t nSprites = static_cast<size_t>(t.Setting("sprites"));
    const int nRemap = t.Setting("remap");
    if (!nSprites || t.aIns.size() != nSprites + (nRemap ? 2 : 0))
    {
        sError = "a dc6map line whose inputs don't fit its settings";
        return false;
    }
    std::vector<std::vector<unsigned char>> aSprites(nSprites);
    std::vector<unsigned char> aIn;
    for (size_t i = 0; i < nSprites; ++i)
    {
        if (!aArchives[i]->Read(t.aIns[i].c_str(), aIn, sError))
            return false;
        const std::string sIn = Lower(t.aIns[i]), n = "." + std::to_string(i);
        const bool bCl2 = sIn.size() >= 4 && sIn.compare(sIn.size() - 4, 4, ".cl2") == 0;
        if (sIn.size() >= 4 && sIn.compare(sIn.size() - 4, 4, ".dc6") == 0)   // a DC6 of Diablo II's own, as it is
        {
            aSprites[i].swap(aIn);
            continue;
        }
        if (!SpriteToDc6(aIn, bCl2, t.Setting(("width" + n).c_str()), t.Setting(("dx" + n).c_str()),
                         t.Setting(("dy" + n).c_str()), aSprites[i], sError))
            return false;
    }
    unsigned char aTable[256];
    if (nRemap)
    {
        std::vector<unsigned char> aD1, aD2;
        if (!aArchives[nSprites]->Read(t.aIns[nSprites].c_str(), aD1, sError) ||
            !aArchives[nSprites + 1]->Read(t.aIns[nSprites + 1].c_str(), aD2, sError))
            return false;
        if (aD1.size() < 768 || aD2.size() < 768)
        {
            sError = "a palette shorter than 256 colours";
            return false;
        }
        RemapTable(aD1, aD2, nRemap == 2, aTable);
        // tools/engine_pack.py's small font colours, before the table (devilution control.cpp PrintChar)
        const auto itTint = t.aSettings.find("tint");
        if (itTint != t.aSettings.end())
        {
            unsigned char aTinted[256];
            for (int v = 0; v < 256; ++v)
            {
                int u = v;
                if (itTint->second == "gold" && v >= 240)
                    u = v >= 254 ? 207 : v - 240 + 194;
                else if (itTint->second == "blue" && v >= 240)
                    u = v > 253 ? 191 : v - 240 + 178;
                else if (itTint->second == "red" && v >= 240)
                    u = v - 240 + 224;
                else if (itTint->second != "gold" && itTint->second != "blue" && itTint->second != "red")
                {
                    sError = "a tint this converter doesn't know";
                    return false;
                }
                aTinted[v] = aTable[u];
            }
            std::memcpy(aTable, aTinted, 256);
        }
    }
    if (t.sOp == "dc6scale")
    {
        // tools/convert_derived.py's KINDS: R as they are, N the table, K C O S G engine_pack.spell_trans then the table
        static const char* kKinds = "NSKCOG";
        unsigned char aKinds[6][256];
        for (int k = 0; k < 6; ++k)
        {
            int aTrans[256];
            for (int v = 0; v < 256; ++v)
                aTrans[v] = v;
            if (k)
            {
                aTrans[255] = 0;
                const int nTo = kKinds[k] == 'K' ? 176 : kKinds[k] == 'C' ? 160 : kKinds[k] == 'O' ? 208 : -1;
                if (kKinds[k] == 'G')   // Diablo's "no spell" (SetSpellTrans RSPLTYPE_INVALID): greys, each run's last black
                {
                    aTrans[144] = 241;
                    aTrans[145] = 243;
                    aTrans[146] = 245;
                    for (int n = 0; n < 15; ++n)
                        for (int nFrom : {160, 192, 208})
                            aTrans[nFrom + n] = 240 + n;
                    for (int nFrom : {160, 192, 208})
                        aTrans[nFrom + 15] = 0;
                }
                if (nTo >= 0)
                {
                    aTrans[144] = nTo + 1;
                    aTrans[145] = nTo + 3;
                    aTrans[146] = nTo + 5;
                    for (int n = 0; n < 16; ++n)
                        for (int nFrom : {160, 192, 208})
                            if (nFrom != nTo)
                                aTrans[nFrom + n] = nTo + n;
                }
            }
            for (int v = 0; v < 256; ++v)
                aKinds[k][v] = nRemap ? aTable[aTrans[v]] : static_cast<unsigned char>(aTrans[v]);
        }
        const auto itFrames = t.aSettings.find("frames");
        if (itFrames == t.aSettings.end())
        {
            sError = "a dc6scale line without its frames";
            return false;
        }
        std::vector<ScaleFrame> aFrames;
        for (const std::string& sItem : Split(itFrames->second, ','))
        {
            // I.B:W:H:K
            const std::vector<std::string> aParts = Split(sItem, ':');
            const size_t nDot = aParts[0].find('.');
            if (aParts.size() != 4 || nDot == std::string::npos || aParts[3].size() != 1)
            {
                sError = "a dc6scale line with a bad frame";
                return false;
            }
            ScaleFrame f;
            f.nInput = static_cast<size_t>(std::atoi(aParts[0].c_str()));
            f.nFrame = static_cast<size_t>(std::atol(aParts[0].c_str() + nDot + 1));
            f.nWidth = std::atoi(aParts[1].c_str());
            f.nHeight = std::atoi(aParts[2].c_str());
            const char* pKind = aParts[3][0] == 'R' ? nullptr : std::strchr(kKinds, aParts[3][0]);
            if (aParts[3][0] != 'R' && !pKind)
            {
                sError = "a dc6scale line with a colour kind this converter doesn't know";
                return false;
            }
            f.pTable = pKind ? aKinds[pKind - kKinds] : nullptr;
            aFrames.push_back(f);
        }
        return ScaleDc6(aSprites, aFrames, aOut, sError);
    }
    const auto itPad = t.aSettings.find("pad");
    if (t.sOp == "dc6pad")
    {
        if (itPad == t.aSettings.end())
        {
            sError = "a dc6pad line without its pad";
            return false;
        }
        std::vector<std::vector<PadFrame>> aPad;
        for (const std::string& sDirection : Split(itPad->second, '/'))
        {
            aPad.emplace_back();
            if (sDirection.empty())
                continue;
            for (const std::string& sItem : Split(sDirection, ','))
            {
                // I.B:W:H:X:Y:OX:OY
                const std::vector<std::string> aParts = Split(sItem, ':');
                const size_t nDot = aParts[0].find('.');
                if (aParts.size() != 7 || nDot == std::string::npos)
                {
                    sError = "a dc6pad line with a bad frame";
                    return false;
                }
                PadFrame f;
                f.nInput = static_cast<size_t>(std::atoi(aParts[0].c_str()));
                f.nFrame = static_cast<size_t>(std::atol(aParts[0].c_str() + nDot + 1));
                f.nWidth = std::atoi(aParts[1].c_str());
                f.nHeight = std::atoi(aParts[2].c_str());
                f.nX = std::atoi(aParts[3].c_str());
                f.nY = std::atoi(aParts[4].c_str());
                f.nOx = std::atoi(aParts[5].c_str());
                f.nOy = std::atoi(aParts[6].c_str());
                aPad.back().push_back(f);
            }
        }
        return PadDc6(aSprites, nRemap ? aTable : nullptr, aPad, aOut, sError);
    }
    const int nLift = t.Setting("lift");
    const auto it = t.aSettings.find("map");
    if (it == t.aSettings.end())
    {
        sError = "a dc6map line without its map";
        return false;
    }
    std::vector<std::vector<MapFrame>> aMap;
    for (const std::string& sDirection : Split(it->second, '/'))
    {
        aMap.emplace_back();
        if (sDirection.empty())
            continue;
        for (std::string sItem : Split(sDirection, ','))
        {
            int nOwn = nLift;
            const size_t nAt = sItem.find('@');
            if (nAt != std::string::npos)
            {
                nOwn = std::atoi(sItem.c_str() + nAt + 1);
                sItem.resize(nAt);
            }
            size_t nInput = 0;
            const size_t nDot = sItem.find('.');
            if (nDot != std::string::npos)
            {
                nInput = static_cast<size_t>(std::atoi(sItem.c_str()));
                sItem = sItem.substr(nDot + 1);
            }
            const size_t nDash = sItem.find('-');
            const size_t nFrom = static_cast<size_t>(std::atol(sItem.c_str()));
            const size_t nTo = nDash == std::string::npos ? nFrom : static_cast<size_t>(std::atol(sItem.c_str() + nDash + 1));
            if (nTo < nFrom || nTo - nFrom > 100000)
            {
                sError = "a dc6map line with a bad frame run";
                return false;
            }
            for (size_t f = nFrom; f <= nTo; ++f)
                aMap.back().push_back({nInput, f, nOwn});
        }
    }
    const auto itCut = t.aSettings.find("cut");
    if (!AssembleDc6(aSprites, nRemap ? aTable : nullptr, aMap, aOut, sError,
                     itCut == t.aSettings.end() ? kNoCut : std::atoi(itCut->second.c_str()), t.Setting("fit")))
        return false;
    if (t.Setting("reverse"))
        ReverseDc6(aOut);
    return true;
}

// The recipe's operations on one file. false and sError when it can't be made.
bool Make(const Task& t, const std::vector<Mpq*>& aArchives, std::vector<unsigned char>& aOut, std::string& sError)
{
    std::vector<unsigned char> aIn;
    if (t.sOp == "cat256")
    {
        // convert_sprites.py: a folder's colour tables, the first 256 bytes of each, as one palshift.dat
        for (size_t i = 0; i < t.aIns.size(); ++i)
        {
            if (!aArchives[i]->Read(t.aIns[i].c_str(), aIn, sError))
                return false;
            aOut.insert(aOut.end(), aIn.begin(), aIn.begin() + std::min<size_t>(aIn.size(), 256));
        }
        return true;
    }
    if (t.sOp == "dc6map" || t.sOp == "dc6pad" || t.sOp == "dc6scale")
        return MakeMapped(t, aArchives, aOut, sError);
    if (t.sOp == "town")
    {
        std::vector<unsigned char> aDuns[4], aTil, aSol;
        if (t.aIns.size() != 6)
        {
            sError = "a town line without its four sectors, TIL and SOL";
            return false;
        }
        for (int k = 0; k < 4; ++k)
            if (!aArchives[k]->Read(t.aIns[k].c_str(), aDuns[k], sError))
                return false;
        if (!aArchives[4]->Read(t.aIns[4].c_str(), aTil, sError) || !aArchives[5]->Read(t.aIns[5].c_str(), aSol, sError))
            return false;
        return TownLevel(aDuns, aTil, aSol, aOut, sError);
    }
    if (t.sOp == "tiles")
    {
        // tools/d1_levels.py's tile_sheets: the CEL, then the MIN
        std::vector<unsigned char> aMin;
        if (t.aIns.size() != 2)
        {
            sError = "a tiles line without its CEL and MIN";
            return false;
        }
        if (!aArchives[0]->Read(t.aIns[0].c_str(), aIn, sError) || !aArchives[1]->Read(t.aIns[1].c_str(), aMin, sError))
            return false;
        const auto itPart = t.aSettings.find("part");
        return TileSheet(aIn, aMin, t.Setting("blocks"), itPart != t.aSettings.end() && itPart->second == "upper", aOut, sError);
    }
    if (t.sOp == "d1pal")
    {
        // tools/d1_levels.py's .d1pal: a level's palette, then each colour's nearest in Diablo II's
        std::vector<unsigned char> aD2;
        if (t.aIns.size() != 2 || !aArchives[0]->Read(t.aIns[0].c_str(), aIn, sError) ||
            !aArchives[1]->Read(t.aIns[1].c_str(), aD2, sError))
            return sError.empty() ? (sError = "a d1pal line without its two palettes", false) : false;
        if (aIn.size() < 768 || aD2.size() < 768)
        {
            sError = "a palette shorter than 256 colours";
            return false;
        }
        unsigned char aTable[256];
        RemapTable(aIn, aD2, false, aTable);
        aOut.assign(aIn.begin(), aIn.begin() + 768);
        aOut.insert(aOut.end(), aTable, aTable + 256);
        return true;
    }
    if (!aArchives[0]->Read(t.aIns[0].c_str(), aIn, sError))
        return false;
    if (t.sOp == "palbgr")
    {
        // convert_sprites.py: a level's palette as Diablo II's pal.dat, 256 colours blue, green, red
        if (aIn.size() < 768)
        {
            sError = "a palette shorter than 256 colours";
            return false;
        }
        for (int i = 0; i < 256; ++i)
            for (int c : {2, 1, 0})
                aOut.push_back(aIn[i * 3 + c]);
        return true;
    }
    if (t.sOp == "dc6")
    {
        const std::string sIn = Lower(t.aIns[0]);
        const bool bCl2 = sIn.size() >= 4 && sIn.compare(sIn.size() - 4, 4, ".cl2") == 0;
        return SpriteToDc6(aIn, bCl2, t.Setting("width"), t.Setting("dx"), t.Setting("dy"), aOut, sError);
    }
    if (t.sOp == "pcxdc6")
        return PcxToDc6(aIn, aOut, sError);
    if (t.sOp == "pcxpal")
        return PcxPalette(aIn, aOut, sError);
    if (t.sOp == "copy")
    {
        aOut.swap(aIn);
        return true;
    }
    if (t.sOp == "wav16")
    {
        Wav16(aIn, aOut);
        return true;
    }
    sError = "the operation \"" + t.sOp + "\" isn't one this converter knows (a newer mod?)";
    return false;
}

int Run(const IblisConvertHost* pHost)
{
    const auto Log = [pHost](const std::string& s) { if (pHost->Log) pHost->Log(s.c_str()); };
    unsigned int nRecipe = 0, nExpected = 0;
    const char* pRecipe = static_cast<const char*>(pHost->ReadModFile("convert\\recipe.txt", &nRecipe));
    const char* pExpected = static_cast<const char*>(pHost->ReadModFile("convert\\expected.txt", &nExpected));
    if (!pRecipe)
    {
        Log("The mod has no convert\\recipe.txt.");
        return 0;
    }
    std::map<std::string, Expected> aExpected;
    if (pExpected)
        for (const auto& f : Lines(pExpected, nExpected))
            if (f.size() >= 3)
            {
                Expected e;
                e.nSize = static_cast<unsigned int>(std::strtoul(f[1].c_str(), nullptr, 10));
                e.nCrc = static_cast<unsigned int>(std::strtoul(f[2].c_str(), nullptr, 16));
                aExpected[Lower(f[0])] = e;
            }
    std::map<std::string, std::string> aSources;   // lower-case name -> path
    for (int i = 0; i < pHost->nSources; ++i)
        if (pHost->aszSourcePaths[i])
            aSources[Lower(pHost->aszSourceNames[i])] = pHost->aszSourcePaths[i];

    std::vector<Task> aTasks;
    std::map<std::string, int> aMissing;   // an optional archive the player hasn't: its files are left out
    for (const auto& f : Lines(pRecipe, nRecipe))
    {
        if (f.size() < 4)
            continue;
        Task t;
        t.sOp = f[0];
        t.sOut = f[1];
        t.aArchives = Split(Lower(f[2]), '|');
        t.aIns = Split(f[3], '|');
        if (t.aArchives.size() != t.aIns.size())
        {
            Log(t.sOut + ": the recipe's line names " + std::to_string(t.aArchives.size()) + " archives for " +
                std::to_string(t.aIns.size()) + " files");
            return 0;
        }
        for (size_t i = 4; i < f.size(); ++i)
        {
            const size_t nEq = f[i].find('=');
            if (nEq != std::string::npos)
                t.aSettings[f[i].substr(0, nEq)] = f[i].substr(nEq + 1);
        }
        bool bHave = true;
        for (const std::string& sArchive : t.aArchives)
            if (!aSources.count(sArchive))
            {
                ++aMissing[sArchive];
                bHave = false;
                break;
            }
        if (!bHave)
            continue;
        if (pHost->HasOutput(t.sOut.c_str()))
            continue;
        aTasks.push_back(t);
    }
    for (const auto& m : aMissing)
        Log("Left out: " + std::to_string(m.second) + " files from " + m.first + ", which wasn't found.");

    const unsigned int nTotal = static_cast<unsigned int>(aTasks.size());
    std::atomic<unsigned int> nNext(0), nDone(0);
    std::atomic<bool> bFailed(false);
    std::mutex tLogLock;
    unsigned int nMismatched = 0;
    const auto Worker = [&]() {
        std::map<std::string, std::unique_ptr<Mpq>> aOpen;   // each thread its own file handles
        std::vector<unsigned char> aOut;
        for (;;)
        {
            if (bFailed || (pHost->Stopped && pHost->Stopped()))
                return;
            const unsigned int i = nNext++;
            if (i >= nTotal)
                return;
            const Task& t = aTasks[i];
            std::string sError;
            std::vector<Mpq*> aArchives;
            for (const std::string& sArchive : t.aArchives)
            {
                std::unique_ptr<Mpq>& pArchive = aOpen[sArchive];
                if (!pArchive)
                {
                    pArchive.reset(new Mpq());
                    if (!pArchive->Open(aSources.at(sArchive), sError))
                    {
                        std::lock_guard<std::mutex> g(tLogLock);
                        Log(sError);
                        bFailed = true;
                        return;
                    }
                }
                aArchives.push_back(pArchive.get());
            }
            aOut.clear();
            if (!Make(t, aArchives, aOut, sError))
            {
                std::lock_guard<std::mutex> g(tLogLock);
                Log(t.sOut + ": " + sError);
                bFailed = true;
                return;
            }
            const auto it = aExpected.find(Lower(t.sOut));
            if (it != aExpected.end() && (it->second.nSize != aOut.size() || it->second.nCrc != Crc32(aOut.data(), aOut.size())))
            {
                std::lock_guard<std::mutex> g(tLogLock);
                if (++nMismatched <= 20)
                    Log(t.sOut + ": made, but not as the mod expects (another version of the game's files?)");
            }
            if (!pHost->WriteOutput(t.sOut.c_str(), aOut.data(), static_cast<unsigned int>(aOut.size())))
            {
                std::lock_guard<std::mutex> g(tLogLock);
                Log(t.sOut + ": can't be written to the cache");
                bFailed = true;
                return;
            }
            const unsigned int nNow = ++nDone;
            if (pHost->Progress)
                pHost->Progress(nNow, nTotal, t.sOut.c_str());
        }
    };
    unsigned int nThreads = std::thread::hardware_concurrency();
    nThreads = std::max(1u, std::min(nThreads ? nThreads : 2u, 8u));
    std::vector<std::thread> aThreads;
    for (unsigned int i = 0; i < nThreads; ++i)
        aThreads.emplace_back(Worker);
    for (auto& t : aThreads)
        t.join();
    if (nMismatched)
        Log(std::to_string(nMismatched) + " files came out other than the mod expects.");
    if (bFailed || nDone != nTotal)
        return 0;
    Log("Made " + std::to_string(nTotal) + " files.");
    return 1;
}

}  // namespace dkconv

extern "C" IBLIS_MOD_EXPORT int IblisModConvert(const IblisConvertHost* pHost)
{
    if (!pHost || pHost->nSize < static_cast<int>(sizeof(IblisConvertHost)))
        return 0;
    try
    {
        return dkconv::Run(pHost);
    }
    catch (...)
    {
        if (pHost->Log)
            pHost->Log("The converter failed (out of memory?).");
        return 0;
    }
}
