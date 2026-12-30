// SPDX-License-Identifier: CC0-1.0
// Test Win32 DLL loading only. No OpenCPN application or plugin callbacks run.
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <cstdio>

static int failed(const char* operation) {
    const DWORD code = GetLastError();
    std::fprintf(stderr, "%s: Win32 error %lu\n", operation, code);
    return 1;
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 4) return 2;
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
    if (!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_USER_DIRS))
        return failed("SetDefaultDllDirectories");
    if (!AddDllDirectory(argv[1])) return failed("AddDllDirectory");
    // LoadLibrary maps an EXE's exports without running the application.
    // Its imports are not initialized, so never call any exported API here.
    HMODULE host = LoadLibraryW(argv[2]);
    if (!host) return failed("Map OpenCPN exports");
    if (!GetProcAddress(host, "AddCanvasContextMenuItemExt"))
        return failed("OpenCPN API 1.20");
    HMODULE plugin = LoadLibraryW(argv[3]);
    if (!plugin) return failed("Load plugin");
    if (!GetProcAddress(plugin, "create_pi") || !GetProcAddress(plugin, "destroy_pi"))
        return failed("Plugin entry points");
    if (!FreeLibrary(plugin)) return failed("Unload plugin");
    std::puts("Windows loader OK: loaded, resolved entry points and unloaded");
    return 0;
}
