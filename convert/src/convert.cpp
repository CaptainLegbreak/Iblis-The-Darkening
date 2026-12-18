// The Darkening's converter (docs/CONVERTER.md): Iblis Engine calls IblisModConvert once, at the first start with the
// mod (Iblis-Engine engine/include/IblisModApi.h, IblisConvertHost), and it makes every file mod/convert/recipe.txt
// lists from the player's own Diablo and Hellfire archives, checking each against mod/convert/expected.txt.
#include "convert.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <thread>

#include "IblisModApi.h"

namespace dkconv {

namespace {

struct Task
{
    std::string sOp, sOut, sArchive, sIn;
};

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

// The recipe's operations on one file. false and sError when it can't be made.
bool Make(const Task& t, Mpq& tArchive, std::vector<unsigned char>& aOut, std::string& sError)
{
    std::vector<unsigned char> aIn;
    if (!tArchive.Read(t.sIn.c_str(), aIn, sError))
        return false;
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
        Task t{f[0], f[1], Lower(f[2]), f[3]};
        if (!aSources.count(t.sArchive))
        {
            ++aMissing[t.sArchive];
            continue;
        }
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
            std::unique_ptr<Mpq>& pArchive = aOpen[t.sArchive];
            std::string sError;
            if (!pArchive)
            {
                pArchive.reset(new Mpq());
                if (!pArchive->Open(aSources[t.sArchive], sError))
                {
                    std::lock_guard<std::mutex> g(tLogLock);
                    Log(sError);
                    bFailed = true;
                    return;
                }
            }
            aOut.clear();
            if (!Make(t, *pArchive, aOut, sError))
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
