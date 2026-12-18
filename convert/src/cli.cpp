// The converter without the engine, for maintainers and its checks (docs/CONVERTER.md): the same IblisModConvert,
// given a host of plain files.
//
//     darkening_convert_cli --mod <the mod's folder, with convert\recipe.txt> --out <a folder>
//                           --source DIABDAT.MPQ=<path> [--source hellfire.mpq=<path> ...] [--threads N]
#include <chrono>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <vector>

#include "IblisModApi.h"

#if defined(_WIN32)
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#define MKDIR(p) mkdir(p, 0755)
#endif

extern "C" int IblisModConvert(const IblisConvertHost* pHost);

namespace {

std::string gMod, gOut;
std::mutex gLock;
std::map<std::string, std::string> gModFiles;

std::string Native(std::string s)
{
    for (char& c : s)
    {
        if (c == '\\' || c == '/')
            c = '/';
        else if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');   // the pack's paths are lower case
    }
    return s;
}

const void* ReadModFile(const char* szPath, unsigned int* pnSize)
{
    std::lock_guard<std::mutex> g(gLock);
    std::string sPath = gMod + "/" + szPath;
    for (char& c : sPath)
        if (c == '\\')
            c = '/';
    auto it = gModFiles.find(sPath);
    if (it == gModFiles.end())
    {
        std::FILE* f = std::fopen(sPath.c_str(), "rb");
        if (!f)
            return nullptr;
        std::string s;
        char a[65536];
        size_t n;
        while ((n = std::fread(a, 1, sizeof(a), f)) > 0)
            s.append(a, n);
        std::fclose(f);
        it = gModFiles.emplace(sPath, s).first;
    }
    *pnSize = static_cast<unsigned int>(it->second.size());
    return it->second.data();
}

int HasOutput(const char* szPath)
{
    struct stat st;
    return stat((gOut + "/" + Native(szPath)).c_str(), &st) == 0;
}

int WriteOutput(const char* szPath, const void* pData, unsigned int nSize)
{
    const std::string sPath = gOut + "/" + Native(szPath);
    for (size_t i = gOut.size() + 1; i < sPath.size(); ++i)
        if (sPath[i] == '/')
            MKDIR(sPath.substr(0, i).c_str());
    const std::string sTemp = sPath + ".part";
    std::FILE* f = std::fopen(sTemp.c_str(), "wb");
    if (!f)
        return 0;
    const bool bOk = !nSize || std::fwrite(pData, 1, nSize, f) == nSize;
    std::fclose(f);
    return bOk && std::rename(sTemp.c_str(), sPath.c_str()) == 0;
}

void Progress(unsigned int nDone, unsigned int nTotal, const char*)
{
    if (nDone % 200 == 0 || nDone == nTotal)
    {
        std::lock_guard<std::mutex> g(gLock);
        std::printf("%u / %u\n", nDone, nTotal);
        std::fflush(stdout);
    }
}

int Stopped() { return 0; }

void Log(const char* szLine)
{
    std::printf("%s\n", szLine);
}

}  // namespace

int main(int argc, char** argv)
{
    std::vector<std::string> aNames, aPaths;
    for (int i = 1; i + 1 < argc; i += 2)
    {
        if (!std::strcmp(argv[i], "--mod"))
            gMod = argv[i + 1];
        else if (!std::strcmp(argv[i], "--out"))
            gOut = argv[i + 1];
        else if (!std::strcmp(argv[i], "--source"))
        {
            const char* pEq = std::strchr(argv[i + 1], '=');
            if (!pEq)
                return 2;
            aNames.emplace_back(static_cast<const char*>(argv[i + 1]), pEq);
            aPaths.emplace_back(pEq + 1);
        }
    }
    if (gMod.empty() || gOut.empty() || aNames.empty())
    {
        std::fprintf(stderr, "darkening_convert_cli --mod FOLDER --out FOLDER --source NAME=PATH [--source ...]\n");
        return 2;
    }
    MKDIR(gOut.c_str());
    std::vector<const char*> aN, aP;
    for (size_t i = 0; i < aNames.size(); ++i)
    {
        aN.push_back(aNames[i].c_str());
        aP.push_back(aPaths[i].c_str());
    }
    IblisConvertHost h = {};
    h.nSize = sizeof(h);
    h.nSources = static_cast<int>(aN.size());
    h.aszSourceNames = aN.data();
    h.aszSourcePaths = aP.data();
    h.ReadModFile = ReadModFile;
    h.HasOutput = HasOutput;
    h.WriteOutput = WriteOutput;
    h.Progress = Progress;
    h.Stopped = Stopped;
    h.Log = Log;
    const auto t0 = std::chrono::steady_clock::now();
    const int nResult = IblisModConvert(&h);
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%s in %.1f s\n", nResult ? "done" : "FAILED", s);
    return nResult ? 0 : 1;
}
