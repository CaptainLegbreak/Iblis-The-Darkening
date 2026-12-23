/* The Darkening's native code on Linux (native/linux/build.sh): the few Win32 names it and Devilution's headers use, so
 * the sources compile unchanged. Iblis Engine loads the .so beside the manifest's .dll (Iblis-Engine docs/LINUX.md). */
#ifndef DARKENING_LINUX_WINDOWS_H
#define DARKENING_LINUX_WINDOWS_H
#include <dlfcn.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

typedef unsigned char BYTE, BOOLEAN, UCHAR;
typedef unsigned short WORD;
typedef unsigned int DWORD;   /* 32 bits, as on Windows */
typedef int BOOL, LONG, HRESULT;
typedef char CHAR;
typedef const void *LPCVOID;
typedef void *PEXCEPTION_POINTERS;
typedef unsigned int UINT, COLORREF, ULONG;
typedef void *HANDLE, *HWND, *HINSTANCE, *HMODULE, *HDC, *HGLOBAL, *HMENU, *LPVOID, *LPTOP_LEVEL_EXCEPTION_FILTER, *HBITMAP;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef DWORD *LPDWORD;
typedef intptr_t LRESULT, LPARAM;
typedef uintptr_t WPARAM;
typedef struct { LONG left, top, right, bottom; } RECT;
typedef struct { LONG x, y; } POINT;
typedef struct { DWORD dwLowDateTime, dwHighDateTime; } FILETIME;
typedef struct { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;
typedef struct { HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; } MSG;
typedef struct { DWORD dwFileAttributes; char cFileName[260]; } WIN32_FIND_DATAA, WIN32_FIND_DATA;
typedef struct { void *p; } CRITICAL_SECTION;
#define CALLBACK
#define WINAPI
#define APIENTRY
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
typedef LRESULT (*WNDPROC)(HWND, UINT, WPARAM, LPARAM);
typedef int (*FARPROC)();
#define __stdcall
#define __fastcall
#define __cdecl

#define ZeroMemory(p, n) memset((p), 0, (n))
#define FillMemory(p, n, v) memset((p), (v), (n))
#define __forceinline inline
#define _stricmp strcasecmp
#define _strnicmp strncasecmp

/* windows.h's max and min macros */
template <class A, class B> static inline A max(A a, B b) { return a > (A)b ? a : (A)b; }
template <class A, class B> static inline A min(A a, B b) { return a < (A)b ? a : (A)b; }
static inline void Sleep(DWORD) {}
static inline BOOL ReleaseCapture() { return TRUE; }

/* ---- libraries: "darkening.dll" is darkening.so, both in the folder this code was loaded from ---- */
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 4
#define GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT 2
static inline const char *DarkeningLinuxPath(const char *szWindows, char *szOut, size_t nOut)
{
	Dl_info t;
	const char *pBase = strrchr(szWindows, '\\');
	pBase = pBase ? pBase + 1 : szWindows;
	const size_t n = strlen(pBase);
	const char *pSlash = dladdr((void *)&DarkeningLinuxPath, &t) && t.dli_fname ? strrchr(t.dli_fname, '/') : NULL;
	snprintf(szOut, nOut, "%.*s%.*s.so", pSlash ? (int)(pSlash - t.dli_fname + 1) : 0, pSlash ? t.dli_fname : "",
	    (int)(n > 4 ? n - 4 : n), pBase);
	return szOut;
}
static inline HMODULE GetModuleHandleA(const char *szName)
{
	char szSo[1024];
	return dlopen(DarkeningLinuxPath(szName, szSo, sizeof(szSo)), RTLD_NOW | RTLD_NOLOAD);
}
static inline HMODULE LoadLibraryA(const char *szName)
{
	char szSo[1024];
	return dlopen(DarkeningLinuxPath(szName, szSo, sizeof(szSo)), RTLD_NOW | RTLD_LOCAL);
}
static inline BOOL GetModuleHandleExA(DWORD, LPCSTR, HMODULE *ph) { *ph = NULL; return TRUE; }
static inline DWORD GetModuleFileNameA(HMODULE, char *sz, DWORD n) { return (DWORD)snprintf(sz, n, ".\\darkening.dll"); }
static inline FARPROC GetProcAddress(HMODULE h, const char *szName) { return (FARPROC)dlsym(h, szName); }
extern "C" inline DWORD GetTickCount(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (DWORD)(t.tv_sec * 1000ull + t.tv_nsec / 1000000);
}

/* ---- files (the automap's save) ---- */
#define INVALID_HANDLE_VALUE ((HANDLE)NULL)
enum { GENERIC_READ = 1, GENERIC_WRITE = 2, FILE_SHARE_READ = 1, OPEN_EXISTING = 3, CREATE_ALWAYS = 2, MOVEFILE_REPLACE_EXISTING = 1 };
static inline char *DarkeningLinuxFile(const char *szPath, char *szOut, size_t nOut)
{
	snprintf(szOut, nOut, "%s", szPath);
	for (char *p = szOut; *p; p++)
		if (*p == '\\')
			*p = '/';
	return szOut;
}
static inline HANDLE CreateFileA(const char *szPath, DWORD nAccess, DWORD, void *, DWORD, DWORD, HANDLE)
{
	char sz[1024];
	return fopen(DarkeningLinuxFile(szPath, sz, sizeof(sz)), nAccess == GENERIC_WRITE ? "wb" : "rb");
}
static inline DWORD GetFileSize(HANDLE h, DWORD *)
{
	FILE *f = (FILE *)h;
	fseek(f, 0, SEEK_END);
	const DWORD n = (DWORD)ftell(f);
	rewind(f);
	return n;
}
static inline BOOL ReadFile(HANDLE h, void *p, DWORD n, DWORD *pnRead, void *)
{
	*pnRead = (DWORD)fread(p, 1, n, (FILE *)h);
	return TRUE;
}
static inline BOOL WriteFile(HANDLE h, const void *p, DWORD n, DWORD *pnWritten, void *)
{
	*pnWritten = (DWORD)fwrite(p, 1, n, (FILE *)h);
	return TRUE;
}
static inline BOOL CloseHandle(HANDLE h) { return fclose((FILE *)h) == 0; }
static inline BOOL MoveFileExA(const char *szFrom, const char *szTo, DWORD)
{
	char a[1024], b[1024];
	return rename(DarkeningLinuxFile(szFrom, a, sizeof(a)), DarkeningLinuxFile(szTo, b, sizeof(b))) == 0;
}
#endif
