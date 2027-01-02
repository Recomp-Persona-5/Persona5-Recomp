/* A stand-in for the game, to check lanceur/LANCER.sh under Wine: are the paths and the settings it is given usable? */
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static int opens(const wchar_t* dir, const wchar_t* name)
{
    wchar_t path[1024];
    swprintf(path, 1024, L"%ls%ls", dir ? dir : L"?", name);
    FILE* f = _wfopen(path, L"rb");
    if (f) fclose(f);
    else fwprintf(stderr, L"cannot open %ls\n", path);
    return f != NULL;
}

int wmain(int argc, wchar_t** argv)
{
    const wchar_t* fps = _wgetenv(L"P5_FPS");
    if (argc != 3 || !opens(argv[1], L"") || !opens(argv[2], L"\\PS3_GAME\\USRDIR\\hdd.cpk") ||
        !opens(_wgetenv(L"PS3_VFS_ROOT"), L"\\PS3_GAME\\USRDIR\\hdd.cpk") || !fps || wcscmp(fps, L"60"))
        return 1;
    fprintf(stderr, "[autoboot] done\n");
    for (int i = 0; i < 6; i++)
        fprintf(stderr, "[frametime] t=%ds 59.0 fps, mean 16.9 ms, worst 20.0 ms, 0 of 295 frames over 34 ms\n", 5 * i + 5);
    return 0;
}
