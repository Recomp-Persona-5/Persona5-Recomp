/* Persona 5 Recomp: the small window a player opens. No game code here: it runs installer.ps1, which builds the
 * game from the player's own disc, then LANCER.bat, and edits REGLAGES.txt.
 *
 *   Persona5Recomp-Launcher.exe                                   the window
 *   Persona5Recomp-Launcher.exe --prepare --game=<iso> [--data <dir>]   build, no window, progress on stdout
 *   Persona5Recomp-Launcher.exe --play [--data <dir>]                   play, returns the game's exit code
 *
 * Built by outils/faire_release.py. */
#include <windows.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <wchar.h>

#define LONG_PATH 2048
enum { ID_INSTALL = 100, ID_PLAY, ID_SAVES, ID_LOGS, ID_SCALE, ID_FPS, ID_DISPLAY, ID_OVERLAY, ID_LOGOS };

static wchar_t g_here[LONG_PATH], g_data[LONG_PATH], g_game[LONG_PATH];
static int g_fr;
static HWND g_wnd, g_status;
static HANDLE g_child;
static int g_child_is_game;

static const wchar_t* T(const wchar_t* fr, const wchar_t* en) { return g_fr ? fr : en; }
static int exists(const wchar_t* p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static wchar_t* in_game(const wchar_t* name)
{
    static wchar_t p[4][LONG_PATH];
    static int i;
    i = (i + 1) & 3;
    _snwprintf(p[i], LONG_PATH - 1, L"%ls\\%ls", g_game, name);
    return p[i];
}
/* The game in place was built by this version: installer.ps1 leaves version-<lanceur/VERSION.txt>.txt beside it. After
 * an update the old exe is still there and would be played without anything of the new one. */
static int up_to_date(void)
{
    char v[64] = "";
    wchar_t p[LONG_PATH], name[96];
    _snwprintf(p, LONG_PATH - 1, L"%ls\\lanceur\\VERSION.txt", g_here);
    p[LONG_PATH - 1] = 0;
    FILE* f = _wfopen(p, L"rb");
    if (!f) return 1;
    if (!fgets(v, sizeof v, f)) v[0] = 0;
    fclose(f);
    v[strcspn(v, "\r\n")] = 0;
    _snwprintf(name, 95, L"version-%hs.txt", v);
    name[95] = 0;
    return !*v || exists(in_game(name));
}
static int installed(void) { return exists(in_game(L"Persona5Recomp.exe")) && exists(in_game(L"LANCER.bat")); }

/* ---- settings: NAME=value lines of REGLAGES.txt, everything else in the file is kept ---- */

static const wchar_t* settings_file(void)
{
    const wchar_t* p = in_game(L"REGLAGES.txt");
    if (!exists(p)) {
        wchar_t from[LONG_PATH];
        _snwprintf(from, LONG_PATH - 1, L"%ls\\lanceur\\REGLAGES.txt", g_here);
        CopyFileW(from, p, TRUE);
    }
    return p;
}

static void setting_get(const char* name, char* out, size_t n, const char* def)
{
    char line[512];
    const size_t l = strlen(name);
    snprintf(out, n, "%s", def);
    FILE* f = _wfopen(settings_file(), L"rb");
    if (!f) return;
    while (fgets(line, sizeof line, f))
        if (!strncmp(line, name, l) && line[l] == '=') {
            line[strcspn(line, "\r\n")] = 0;
            snprintf(out, n, "%s", line + l + 1);
        }
    fclose(f);
}

static void setting_set(const char* name, const char* value)
{
    static char text[65536], out[66560];
    const size_t l = strlen(name);
    size_t n = 0, o = 0;
    int done = 0;
    FILE* f = _wfopen(settings_file(), L"rb");
    if (f) { n = fread(text, 1, sizeof text - 1, f); fclose(f); }
    text[n] = 0;
    for (char* p = text; *p;) {
        char* e = strchr(p, '\n');
        const size_t len = e ? (size_t)(e - p) + 1 : strlen(p);
        if (!strncmp(p, name, l) && p[l] == '=') {
            if (!done) o += snprintf(out + o, sizeof out - o, "%s=%s\r\n", name, value);
            done = 1;
        } else if (o + len < sizeof out) { memcpy(out + o, p, len); o += len; }
        p += len;
    }
    if (!done) o += snprintf(out + o, sizeof out - o, "%s%s=%s\r\n", o && out[o - 1] != '\n' ? "\r\n" : "", name, value);
    f = _wfopen(settings_file(), L"wb");
    if (f) { fwrite(out, 1, o, f); fclose(f); }
}

/* ---- programs ---- */

static HANDLE run(wchar_t* cmd, const wchar_t* dir, DWORD flags, int inherit)
{
    STARTUPINFOW si = { .cb = sizeof si };
    PROCESS_INFORMATION pi;
    if (inherit) {
        si.dwFlags = STARTF_USESTDHANDLES;
        si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
        si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
        si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    }
    if (!CreateProcessW(NULL, cmd, NULL, NULL, inherit, flags, NULL, dir, &si, &pi)) return NULL;
    CloseHandle(pi.hThread);
    return pi.hProcess;
}

static HANDLE start_install(const wchar_t* iso, int quiet)
{
    static wchar_t cmd[3 * LONG_PATH];
    _snwprintf(cmd, 3 * LONG_PATH - 1,
               L"powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"%ls\\installer.ps1\" -Iso \"%ls\" -Travail \"%ls\"%ls",
               g_here, iso, g_data, quiet ? L"" : L" -Pause");
    return run(cmd, g_here, quiet ? CREATE_NO_WINDOW : CREATE_NEW_CONSOLE, quiet);
}

static HANDLE start_game(int inherit)
{
    static wchar_t cmd[LONG_PATH + 64];
    SetEnvironmentVariableW(L"P5_SANS_PAUSE", L"1");
    _snwprintf(cmd, LONG_PATH + 63, L"cmd.exe /d /s /c \"\"%ls\"\"", in_game(L"LANCER.bat"));
    return run(cmd, g_game, CREATE_NO_WINDOW, inherit);
}

static int wait_code(HANDLE h)
{
    DWORD code = 1;
    if (!h) return 1;
    WaitForSingleObject(h, INFINITE);
    GetExitCodeProcess(h, &code);
    CloseHandle(h);
    return (int)code;
}

/* ---- the window ---- */

static const struct { int id; const char* name; const char* def; int n; struct { const char* value; const wchar_t *fr, *en; } c[4]; } kCombo[] = {
    { ID_SCALE, "RSX_SCALE", "1", 4, { { "1", L"720p (PS3)", L"720p (PS3)" }, { "1.5", L"1080p", L"1080p" }, { "2", L"1440p", L"1440p" }, { "3", L"4K", L"4K" } } },
    { ID_FPS, "P5_FPS", "60", 2, { { "60", L"60", L"60" }, { "30", L"30 (PS3)", L"30 (PS3)" } } },
    { ID_DISPLAY, "RSX_DISPLAY", "windowed", 2, { { "windowed", L"Fenêtre", L"Window" }, { "borderless", L"Plein écran", L"Full screen" } } },
};

static void refresh(void)
{
    const int ok = installed(), busy = g_child != NULL;
    const wchar_t* s =
        busy && g_child_is_game ? T(L"Le jeu est lancé.", L"The game is running.") :
        busy ? T(L"Installation en cours dans l'autre fenêtre. Compter 15 minutes à plus d'une heure.",
                 L"Installing, see the other window. Allow 15 minutes to over an hour.") :
        ok && !up_to_date() ? T(L"Nouvelle version : cliquez sur Installer avec le même ISO pour en profiter. Vos sauvegardes sont gardées.",
                                L"New version: click Install with the same ISO to get it. Your saves are kept.") :
        ok ? T(L"Prêt à jouer.", L"Ready to play.") :
        T(L"Choisissez l'ISO déchiffré de votre disque européen (BLES02247).",
          L"Choose the decrypted ISO of your European disc (BLES02247).");
    SetWindowTextW(g_status, s);
    EnableWindow(GetDlgItem(g_wnd, ID_PLAY), ok && !busy);
    EnableWindow(GetDlgItem(g_wnd, ID_INSTALL), !busy);
    for (int id = ID_SAVES; id <= ID_LOGOS; ++id) EnableWindow(GetDlgItem(g_wnd, id), ok);
    if (!ok) return;
    for (unsigned i = 0; i < sizeof kCombo / sizeof *kCombo; ++i) {
        char v[64];
        setting_get(kCombo[i].name, v, sizeof v, kCombo[i].def);
        int sel = -1;
        for (int k = 0; k < kCombo[i].n; ++k) if (!strcmp(v, kCombo[i].c[k].value)) sel = k;
        SendDlgItemMessageW(g_wnd, kCombo[i].id, CB_SETCURSEL, sel, 0);
    }
    char v[64];
    setting_get("P5_OVERLAY", v, sizeof v, "1");
    CheckDlgButton(g_wnd, ID_OVERLAY, strcmp(v, "0") ? BST_CHECKED : BST_UNCHECKED);
    setting_get("P5_AUTOBOOT", v, sizeof v, "1");
    CheckDlgButton(g_wnd, ID_LOGOS, strcmp(v, "0") ? BST_UNCHECKED : BST_CHECKED);
}

static HWND add(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, g_wnd, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}

static void build_window(void)
{
    const DWORD tab = WS_TABSTOP;
    g_status = add(L"STATIC", L"", 0, 20, 18, 400, 34, 0);
    add(L"BUTTON", T(L"Jouer", L"Play"), tab | BS_DEFPUSHBUTTON, 20, 58, 195, 40, ID_PLAY);
    add(L"BUTTON", T(L"Installer ou mettre à jour...", L"Install or update..."), tab, 225, 58, 195, 40, ID_INSTALL);
    const wchar_t* names[3] = { T(L"Résolution", L"Resolution"), T(L"Images par seconde", L"Frames per second"), T(L"Affichage", L"Display") };
    for (int i = 0; i < 3; ++i) {
        add(L"STATIC", names[i], 0, 20, 118 + 32 * i, 150, 20, 0);
        HWND c = add(L"COMBOBOX", L"", tab | CBS_DROPDOWNLIST, 225, 114 + 32 * i, 195, 160, kCombo[i].id);
        for (int k = 0; k < kCombo[i].n; ++k) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)T(kCombo[i].c[k].fr, kCombo[i].c[k].en));
    }
    add(L"BUTTON", T(L"Compteur de FPS", L"FPS counter"), tab | BS_AUTOCHECKBOX, 20, 214, 195, 22, ID_OVERLAY);
    add(L"BUTTON", T(L"Logos et intro au démarrage", L"Logos and intro at start"), tab | BS_AUTOCHECKBOX, 225, 214, 195, 22, ID_LOGOS);
    add(L"BUTTON", T(L"Sauvegardes", L"Saves"), tab, 20, 248, 195, 28, ID_SAVES);
    add(L"BUTTON", T(L"Journaux", L"Logs"), tab, 225, 248, 195, 28, ID_LOGS);
}

static void on_install(void)
{
    static wchar_t iso[LONG_PATH];
    OPENFILENAMEW o = { .lStructSize = sizeof o, .hwndOwner = g_wnd, .lpstrFile = iso, .nMaxFile = LONG_PATH,
                        .lpstrFilter = L"ISO\0*.iso\0", .lpstrTitle = T(L"Votre ISO déchiffré de Persona 5", L"Your decrypted Persona 5 ISO"),
                        .Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR };
    if (!GetOpenFileNameW(&o)) return;
    g_child_is_game = 0;
    g_child = start_install(iso, 0);
}

static void open_dir(const wchar_t* name)
{
    const wchar_t* p = in_game(name);
    ShellExecuteW(g_wnd, L"open", exists(p) ? p : g_game, NULL, NULL, SW_SHOWNORMAL);
}

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM b)
{
    switch (m) {
    case WM_TIMER:
        if (g_child && WaitForSingleObject(g_child, 0) == WAIT_OBJECT_0) {
            const int game = g_child_is_game, code = wait_code(g_child);
            g_child = NULL;
            refresh();
            if (code) MessageBoxW(w, game ? T(L"Le jeu s'est arrêté sur une erreur. Les détails sont dans Journaux.",
                                              L"The game stopped on an error. Details are in Logs.")
                                          : T(L"L'installation n'est pas finie. Relancez-la : elle reprend où elle s'est arrêtée.",
                                              L"The installation did not finish. Run it again: it resumes where it stopped."),
                                  L"Persona 5 Recomp", MB_ICONWARNING);
        }
        return 0;
    case WM_COMMAND: {
        const int id = LOWORD(a);
        if (HIWORD(a) == CBN_SELCHANGE)
            for (unsigned i = 0; i < sizeof kCombo / sizeof *kCombo; ++i)
                if (kCombo[i].id == id) {
                    const int k = (int)SendMessageW((HWND)b, CB_GETCURSEL, 0, 0);
                    if (k >= 0) setting_set(kCombo[i].name, kCombo[i].c[k].value);
                }
        if (HIWORD(a) != BN_CLICKED) return 0;
        if (id == ID_INSTALL) { on_install(); refresh(); }
        if (id == ID_PLAY || id == IDOK) if (installed() && !g_child) { g_child_is_game = 1; g_child = start_game(0); refresh(); }
        if (id == ID_OVERLAY) setting_set("P5_OVERLAY", IsDlgButtonChecked(w, id) ? "1" : "0");
        if (id == ID_LOGOS) setting_set("P5_AUTOBOOT", IsDlgButtonChecked(w, id) ? "0" : "1");
        if (id == ID_SAVES) open_dir(L"hdd0\\home\\00000001\\savedata");
        if (id == ID_LOGS) open_dir(L"logs");
        return 0;
    }
    case WM_CTLCOLORSTATIC: SetBkMode((HDC)a, TRANSPARENT); return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, m, a, b);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR line, int show)
{
    (void)prev; (void)line;
    int argc, prepare = 0, play = 0;
    const wchar_t* iso = NULL;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    g_fr = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
    GetModuleFileNameW(NULL, g_here, LONG_PATH);
    *wcsrchr(g_here, L'\\') = 0;
    if (!GetEnvironmentVariableW(L"RECOMPLAUNCHER_DATA", g_data, LONG_PATH)) _snwprintf(g_data, LONG_PATH - 1, L"%ls\\travail", g_here);
    for (int i = 1; i < argc; ++i) {
        if (!wcscmp(argv[i], L"--prepare")) prepare = 1;
        else if (!wcscmp(argv[i], L"--play")) play = 1;
        else if (!wcsncmp(argv[i], L"--game=", 7)) iso = argv[i] + 7;
        else if (!wcscmp(argv[i], L"--data") && i + 1 < argc) _snwprintf(g_data, LONG_PATH - 1, L"%ls", argv[++i]);
    }
    _snwprintf(g_game, LONG_PATH - 1, L"%ls\\jeu", g_data);
    if (prepare) return iso ? wait_code(start_install(iso, 1)) : 2;
    if (play) return installed() ? wait_code(start_game(1)) : 2;

    WNDCLASSW c = { .lpfnWndProc = proc, .hInstance = inst, .lpszClassName = L"P5Lanceur", .hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW),
                    .hIcon = LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION), .hbrBackground = GetSysColorBrush(COLOR_BTNFACE) };
    RegisterClassW(&c);
    RECT r = { 0, 0, 440, 292 };
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRect(&r, style, FALSE);
    g_wnd = CreateWindowExW(0, c.lpszClassName, L"Persona 5 Recomp", style, CW_USEDEFAULT, CW_USEDEFAULT,
                            r.right - r.left, r.bottom - r.top, NULL, NULL, inst, NULL);
    build_window();
    refresh();
    SetTimer(g_wnd, 1, 500, NULL);
    ShowWindow(g_wnd, show);
    for (MSG m; GetMessageW(&m, NULL, 0, 0) > 0;)
        if (!IsDialogMessageW(g_wnd, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
