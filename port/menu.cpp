/* F1 or M: the settings of this port, changed while the game runs and kept in REGLAGES.txt. Opens with L3 + R3 too.
 * M is for the laptops whose F1 is a system key unless Fn is held.
 * F11 switches between window and full screen.
 *
 * The page is drawn by GDI into a bitmap when something on it changes, copied to a texture and laid over the frame
 * by one triangle, which also darkens the game around it. While it is open the game gets no input (menu_filter).
 * A new trophy (trophies.cpp) is shown the same way, in the corner and without the darkening. */
#ifdef _WIN32
#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rsx_draw_engine.h"
#include "port_extension.h"
#include "menu.h"
#include "trophies.h"

extern "C" {
struct CellPadHostPort { uint16_t* buttons; uint8_t *lx, *ly, *rx, *ry, *l2, *r2; };
void cellPad_set_filter(void (*fn)(CellPadHostPort*));
void cellPad_set_merge_host_pads(int on);
const char* cellPad_host_name(void);
void ps3_host_quit(const char* why);
extern volatile int g_pad_rumble_off, g_rsx_display_reload, g_rsx_overlay_keyboard;
extern volatile float g_audio_volume;
extern int g_rsx_aa;
}

int g_p5_hud = 1;
static int s_fr;
bool p5_menu_french(void) { return s_fr != 0; }
static const wchar_t* T(const wchar_t* fr, const wchar_t* en) { return s_fr ? fr : en; }

/* ---- the settings ---- */

struct Choice { const char* value; const wchar_t *fr, *en; };
enum Effect { NOW_DISPLAY, NOW_AA, NOW_VOLUME, NOW_RUMBLE, NOW_HUD, NEXT_START };
struct Setting { const char* name; const wchar_t *fr, *en; int def, n; Choice c[11]; Effect effect; };
#define ON_OFF { { "1", L"Oui", L"On" }, { "0", L"Non", L"Off" } }
static const Setting kSet[] = {
    { "RSX_SCALE", L"Résolution", L"Resolution", 0, 4,
      { { "1", L"720p (PS3)", L"720p (PS3)" }, { "1.5", L"1080p", L"1080p" }, { "2", L"1440p", L"1440p" }, { "3", L"4K", L"4K" } }, NOW_DISPLAY },
    { "RSX_DISPLAY", L"Affichage", L"Display", 0, 2, { { "windowed", L"Fenêtre", L"Window" }, { "borderless", L"Plein écran", L"Full screen" } }, NOW_DISPLAY },
    { "P5_FPS", L"Images par seconde", L"Frames per second", 0, 2, { { "60", L"60", L"60" }, { "30", L"30 (PS3)", L"30 (PS3)" } }, NEXT_START },
    { "RSX_VSYNC", L"Synchro verticale", L"V-sync", 0, 2, ON_OFF, NOW_DISPLAY },
    { "RSX_AA", L"Lissage des contours", L"Edge smoothing", 0, 2, { { "0", L"Non", L"Off" }, { "fxaa", L"FXAA", L"FXAA" } }, NOW_AA },
    { "P5_VOLUME", L"Volume", L"Volume", 10, 11,
      { { "0", L"0 %", L"0%" }, { "10", L"10 %", L"10%" }, { "20", L"20 %", L"20%" }, { "30", L"30 %", L"30%" }, { "40", L"40 %", L"40%" },
        { "50", L"50 %", L"50%" }, { "60", L"60 %", L"60%" }, { "70", L"70 %", L"70%" }, { "80", L"80 %", L"80%" }, { "90", L"90 %", L"90%" },
        { "100", L"100 %", L"100%" } }, NOW_VOLUME },
    { "P5_VIBRATION", L"Vibrations de la manette", L"Controller rumble", 0, 2, ON_OFF, NOW_RUMBLE },
    { "P5_OVERLAY", L"Compteur de FPS et pipelines", L"FPS and pipeline counter", 0, 2, ON_OFF, NOW_HUD },
    { "P5_AUTOBOOT", L"Logos et intro au démarrage", L"Logos and intro at start", 1, 2, { { "0", L"Oui", L"On" }, { "1", L"Non", L"Off" } }, NEXT_START },
};
enum { N_SET = sizeof kSet / sizeof *kSet, ROW_TROPHIES = N_SET, ROW_RESUME, ROW_QUIT, N_ROW };
static int s_val[N_SET];        /* -1: a value of the player's own, kept until it is changed here */
static int s_changed[N_SET];    /* NEXT_START settings changed since the start */

static void apply(int i)
{
    const Setting& s = kSet[i];
    if (s_val[i] < 0) return;
    const char* v = s.c[s_val[i]].value;
    switch (s.effect) {
    case NOW_DISPLAY: g_rsx_display_reload = 1; break;
    case NOW_AA: g_rsx_aa = -1; break;
    case NOW_VOLUME: g_audio_volume = (float)(atoi(v) * atoi(v)) / 10000.f; break;   /* the ear is not linear */
    case NOW_RUMBLE: g_pad_rumble_off = *v == '0'; break;
    case NOW_HUD: g_p5_hud = *v != '0'; break;
    case NEXT_START: break;
    }
}

/* One NAME=value line of REGLAGES.txt; everything else in the file stays. The game runs in its folder (LANCER.bat). */
static void save(const char* name, const char* value)
{
    static char text[65536], out[66560];
    const size_t l = strlen(name);
    size_t n = 0, o = 0;
    bool done = false;
    FILE* f = fopen("REGLAGES.txt", "rb");
    if (!f) return;
    n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    if (n == sizeof text - 1) return;
    text[n] = 0;
    for (char* p = text; *p;) {
        char* e = strchr(p, '\n');
        const size_t len = e ? (size_t)(e - p) + 1 : strlen(p);
        if (!strncmp(p, name, l) && p[l] == '=') {
            if (!done) o += snprintf(out + o, sizeof out - o, "%s=%s\r\n", name, value);
            done = true;
        } else { memcpy(out + o, p, len); o += len; }
        p += len;
    }
    if (!done) o += snprintf(out + o, sizeof out - o, "%s%s=%s\r\n", o && out[o - 1] != '\n' ? "\r\n" : "", name, value);
    f = fopen("REGLAGES.tmp", "wb");
    if (!f) return;
    const bool ok = fwrite(out, 1, o, f) == o;
    if (fclose(f) == 0 && ok) MoveFileExA("REGLAGES.tmp", "REGLAGES.txt", MOVEFILE_REPLACE_EXISTING);
}

static void change(int i, int by)
{
    const Setting& s = kSet[i];
    int v = s_val[i] < 0 ? s.def : s_val[i] + by;
    if (s.effect == NOW_VOLUME) v = v < 0 ? 0 : v >= s.n ? s.n - 1 : v;
    else v = (v + s.n) % s.n;
    if (v == s_val[i]) return;
    s_val[i] = v;
    if (s.effect == NEXT_START) s_changed[i] = 1;
    _putenv_s(s.name, s.c[v].value);
    save(s.name, s.c[v].value);
    apply(i);
    fprintf(stderr, "[menu] %s=%s\n", s.name, s.c[v].value);
}

/* ---- input ---- */

static SRWLOCK s_lock = SRWLOCK_INIT;
static int s_open, s_row, s_dirty, s_quit_asked;
static int s_list, s_top;          /* the trophies are shown instead of the settings, from this one */
enum { LIST_ROWS = 9 };
static const P5Trophy* s_tr; static int s_tr_n, s_tr_got;
static volatile int s_quit;

enum Act { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, OK = 16, BACK = 32, TOGGLE = 64 };
static void act(unsigned a)
{
    if (!a) return;
    s_dirty = 1;
    if (a & TOGGLE) { s_open = !s_open; s_quit_asked = 0; s_list = 0; }
    if (!s_open) return;
    if (s_list) {
        if (a & (BACK | OK)) { s_list = 0; return; }
        s_top += (a & UP ? -1 : 0) + (a & DOWN ? 1 : 0) + (a & LEFT ? -LIST_ROWS : 0) + (a & RIGHT ? LIST_ROWS : 0);
        if (s_top > s_tr_n - LIST_ROWS) s_top = s_tr_n - LIST_ROWS;
        if (s_top < 0) s_top = 0;
        return;
    }
    if (a & BACK) { s_open = 0; return; }
    if (a & UP) { s_row = (s_row + N_ROW - 1) % N_ROW; s_quit_asked = 0; }
    if (a & DOWN) { s_row = (s_row + 1) % N_ROW; s_quit_asked = 0; }
    if (s_row < N_SET) {
        if (a & LEFT) change(s_row, -1);
        else if (a & (RIGHT | OK)) change(s_row, 1);
    } else if (a & OK) {
        if (s_row == ROW_RESUME) s_open = 0;
        else if (s_row == ROW_TROPHIES) { s_list = 1; s_top = 0; }
        else if (s_quit_asked) { s_quit = 1; s_open = 0; }
        else s_quit_asked = 1;
    }
}

/* Pressed now, and again while held for the arrows: 400 ms, then every 110. */
static unsigned edges(unsigned down, unsigned& was, ULONGLONG& next)
{
    const ULONGLONG t = GetTickCount64();
    unsigned a = down & ~was;
    if (a) next = t + 400;
    else if ((down & 15) && t >= next) { a = down & 15; next = t + 110; }
    was = down;
    return a;
}

/* The last word on port 0 before the game reads it. */
static void menu_filter(CellPadHostPort* p)
{
    static unsigned was; static ULONGLONG next; static int owned;
    const unsigned b = *p->buttons;   /* CELL_PAD_CTRL_*: digital 1 in the low byte, digital 2 in the high one */
    enum { L3 = 0x0002, R3 = 0x0004, P_UP = 0x0010, P_RIGHT = 0x0020, P_DOWN = 0x0040, P_LEFT = 0x0080,
           CIRCLE = 0x2000, CROSS = 0x4000 };
    /* While the menu is open the keyboard has its own reading (menu_keys): its arrows come in here as well. */
    AcquireSRWLockExclusive(&s_lock);
    const bool kb = g_rsx_overlay_keyboard && (GetAsyncKeyState(VK_UP) | GetAsyncKeyState(VK_DOWN) | GetAsyncKeyState(VK_LEFT) |
                                               GetAsyncKeyState(VK_RIGHT) | GetAsyncKeyState('Z') | GetAsyncKeyState('X')) & 0x8000;
    unsigned d = (b & L3) && (b & R3) ? TOGGLE : 0;
    if (s_open && !kb) {
        if ((b & P_UP) || *p->ly < 48) d |= UP;
        if ((b & P_DOWN) || *p->ly > 208) d |= DOWN;
        if ((b & P_LEFT) || *p->lx < 48) d |= LEFT;
        if ((b & P_RIGHT) || *p->lx > 208) d |= RIGHT;
        if (b & CROSS) d |= OK;
        if (b & CIRCLE) d |= BACK;
    }
    const int before = s_open;
    act(edges(d, was, next));
    /* After closing, nothing goes to the game until everything is released. */
    if (s_open || before) owned = 1;
    else if (owned && !b && *p->l2 < 30 && *p->r2 < 30) owned = 0;
    const int clear = owned;
    ReleaseSRWLockExclusive(&s_lock);
    if (clear) { *p->buttons = 0; *p->lx = *p->ly = *p->rx = *p->ry = 128; *p->l2 = *p->r2 = 0; }
}

bool p5_focused(void)
{
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    if (w) GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}

/* P5_MENU_KEYS="20:F 22:d 23:r": keys at so many seconds after the first frame, to try the menu without hands.
 * F toggles the menu; u d l r o b are the directions, OK and back. */
static unsigned scripted(void)
{
    static const char* p = getenv("P5_MENU_KEYS");
    static const ULONGLONG t0 = GetTickCount64();
    if (!p || !*p) return 0;
    char* e;
    const double at = strtod(p, &e);
    if (*e != ':' || !e[1]) { p = NULL; return 0; }
    if ((double)(GetTickCount64() - t0) / 1000.0 < at) return 0;
    const char k = e[1];
    p = e + 2;
    while (*p == ' ') p++;
    return k == 'F' ? TOGGLE : k == 'u' ? UP : k == 'd' ? DOWN : k == 'l' ? LEFT : k == 'r' ? RIGHT : k == 'o' ? OK : k == 'b' ? BACK : 0;
}

static void menu_keys(void)
{
    static unsigned was; static ULONGLONG next; static int f11, esc_held;
    unsigned d = 0;
    const bool on = p5_focused();
    auto down = [&](int vk) { return on && (GetAsyncKeyState(vk) & 0x8000) != 0; };
    /* The low bit too: a press and release between two frames, lost otherwise when the picture stops. It is read in the
     * background as well, so that a key typed elsewhere is forgotten. */
    const int f1 = GetAsyncKeyState(VK_F1), m = GetAsyncKeyState('M');
    if (on && (f1 & 0x8001)) d |= TOGGLE;
    if (on && (m & 0x8001)) {   /* not while a name is typed: that window is another one of ours */
        char cls[32] = "";
        GetClassNameA(GetForegroundWindow(), cls, sizeof cls);
        if (!strcmp(cls, "ps3recomp_d3d12_engine")) d |= TOGGLE;
    }
    if (s_open) {
        if (down(VK_UP)) d |= UP;
        if (down(VK_DOWN)) d |= DOWN;
        if (down(VK_LEFT)) d |= LEFT;
        if (down(VK_RIGHT)) d |= RIGHT;
        if (down(VK_RETURN) || down('Z')) d |= OK;
        if (down(VK_ESCAPE) || down('X')) d |= BACK;
    }
    const int f = down(VK_F11);
    if (f && !f11) { change(1, 1); s_dirty = 1; }
    f11 = f;
    act(edges(d, was, next) | scripted());
    /* Escape closes the menu, and twice in a row the game: hold on to it until it is released. */
    if (s_open) esc_held = 1;
    else if (!down(VK_ESCAPE)) esc_held = 0;
    g_rsx_overlay_keyboard = s_open || esc_held;
}

/* ---- the page ---- */

enum { PAGE_W = 640, PAGE_H = 558, NOTE_W = 430, NOTE_H = 78, MAX_SCALE = 3 };
static HDC s_dc;
static uint32_t* s_bits;
static HFONT s_font[3];
static int s_font_k;            /* the scale the fonts are for, in 1/720 of the height */

static COLORREF grade_colour(char g)
{
    return g == 'P' ? RGB(170, 200, 235) : g == 'G' ? RGB(235, 190, 60) : g == 'S' ? RGB(190, 190, 195) : RGB(190, 120, 70);
}

/* The page, or with `note` the notice of a new trophy, at the top left of the bitmap. */
static void paint(int k, const P5Trophy* note)
{
    auto px = [k](int v) { return MulDiv(v, k, 720); };
    if (!s_dc) {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = PAGE_W * MAX_SCALE;
        bi.bmiHeader.biHeight = -PAGE_H * MAX_SCALE;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        s_dc = CreateCompatibleDC(NULL);
        HBITMAP b = CreateDIBSection(s_dc, &bi, DIB_RGB_COLORS, (void**)&s_bits, NULL, 0);
        if (!b) { s_bits = NULL; return; }
        SelectObject(s_dc, b);
        SetBkMode(s_dc, TRANSPARENT);
    }
    if (!s_bits) return;
    if (s_font_k != k) {
        const int size[3] = { 28, 19, 15 }, weight[3] = { FW_BOLD, FW_NORMAL, FW_NORMAL };
        for (int i = 0; i < 3; i++) {
            HFONT f = CreateFontW(-px(size[i]), 0, 0, 0, weight[i], 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Segoe UI");
            SelectObject(s_dc, f);
            if (s_font[i]) DeleteObject(s_font[i]);
            s_font[i] = f;
        }
        s_font_k = k;
    }
    auto box = [&](int x0, int y0, int x1, int y1, COLORREF c) {
        RECT r = { px(x0), px(y0), px(x1), px(y1) };
        SetBkColor(s_dc, c);
        ExtTextOutW(s_dc, 0, 0, ETO_OPAQUE, &r, NULL, 0, NULL);
        SetBkMode(s_dc, TRANSPARENT);
    };
    auto say = [&](int font, COLORREF c, int x0, int y0, int x1, int y1, UINT how, const wchar_t* t) {
        RECT r = { px(x0), px(y0), px(x1), px(y1) };
        SelectObject(s_dc, s_font[font]);
        SetTextColor(s_dc, c);
        DrawTextW(s_dc, t, -1, &r, how | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    };
    const COLORREF white = RGB(255, 255, 255), grey = RGB(170, 170, 170), red = RGB(216, 16, 28);
    if (note) {
        box(0, 0, NOTE_W, NOTE_H, RGB(20, 20, 20));
        box(0, 0, 8, NOTE_H, red);
        box(24, 21, 60, 57, grade_colour(note->grade));
        say(2, grey, 76, 6, NOTE_W - 14, 28, DT_LEFT,
            note->grade == 'P' ? T(L"Trophée de platine", L"Platinum trophy") : note->grade == 'G' ? T(L"Trophée d'or", L"Gold trophy") :
            note->grade == 'S' ? T(L"Trophée d'argent", L"Silver trophy") : T(L"Trophée de bronze", L"Bronze trophy"));
        say(1, white, 76, 26, NOTE_W - 14, 50, DT_LEFT, note->name);
        say(2, grey, 76, 50, NOTE_W - 14, 72, DT_LEFT, note->detail);
        GdiFlush();
        return;
    }
    const int L = 28, R = PAGE_W - 28, H = 34;
    box(0, 0, PAGE_W, PAGE_H, RGB(20, 20, 20));
    box(0, 0, PAGE_W, 54, red);
    say(0, white, L, 0, R, 54, DT_LEFT, s_list ? T(L"Trophées", L"Trophies") : T(L"Réglages", L"Settings"));
    wchar_t count[32];
    _snwprintf(count, 31, L"%d / %d", s_tr_got, s_tr_n);
    count[31] = 0;
    if (s_list) {
        say(1, white, L, 0, R, 54, DT_RIGHT, count);
        if (!s_tr_n) say(1, white, L, 70, R, 104, DT_LEFT, T(L"Le jeu n'a pas encore chargé ses trophées.", L"The game has not loaded its trophies yet."));
        for (int i = s_top, y = 62; i < s_tr_n && i < s_top + LIST_ROWS; i++, y += 50) {
            const P5Trophy& t = s_tr[i];
            const bool secret = t.hidden && !t.unlocked;
            box(L, y + 9, L + 30, y + 39, t.unlocked ? grade_colour(t.grade) : RGB(62, 62, 62));
            say(1, t.unlocked ? white : grey, L + 46, y, R, y + 27, DT_LEFT, secret ? T(L"Trophée caché", L"Hidden trophy") : t.name);
            say(2, grey, L + 46, y + 25, R, y + 46, DT_LEFT, secret ? T(L"Continuez l'histoire.", L"Keep playing.") : t.detail);
        }
        say(2, grey, L, PAGE_H - 36, R, PAGE_H - 10, DT_LEFT, T(L"Flèches : défiler     Rond, Échap ou Entrée : retour", L"Arrows: scroll     Circle, Esc or Enter: back"));
        GdiFlush();
        return;
    }
    int y = 64;
    for (int i = 0; i < N_ROW; i++, y += H) {
        if (i == ROW_TROPHIES) y += 6;
        const bool sel = i == s_row;
        if (sel) box(12, y, PAGE_W - 12, y + H, RGB(62, 62, 62));
        if (sel) box(12, y, 16, y + H, red);
        if (i < N_SET) {
            const Setting& s = kSet[i];
            wchar_t v[96], own[48];
            const wchar_t* name;
            if (s_val[i] >= 0) name = T(s.c[s_val[i]].fr, s.c[s_val[i]].en);
            else { const char* e = getenv(s.name); _snwprintf(own, 47, L"%hs", e ? e : ""); own[47] = 0; name = own; }
            _snwprintf(v, 95, sel ? L"\x2039  %ls  \x203A" : L"%ls", name);
            v[95] = 0;
            say(1, white, L, y, 400, y + H, DT_LEFT, T(s.fr, s.en));
            say(1, sel ? white : grey, 360, y, R, y + H, DT_RIGHT, v);
        } else
            say(1, white, L, y, R, y + H, DT_LEFT,
                i == ROW_TROPHIES ? T(L"Trophées", L"Trophies") :
                i == ROW_RESUME ? T(L"Reprendre", L"Resume") :
                s_quit_asked ? T(L"Quitter sans sauvegarder ? Validez encore une fois.", L"Quit without saving? Confirm once more.") :
                               T(L"Quitter le jeu", L"Quit the game"));
    }
    if (s_tr_n) say(1, s_row == ROW_TROPHIES ? white : grey, 360, 70 + N_SET * H, R, 70 + N_SET * H + H, DT_RIGHT, count);
    wchar_t line[160];
    const char* pad = cellPad_host_name();
    if (s_row < N_SET && kSet[s_row].effect == NEXT_START)
        _snwprintf(line, 159, L"%ls", s_changed[s_row] ? T(L"Enregistré. Prend effet au prochain lancement.", L"Saved. Takes effect the next time you start the game.")
                                                       : T(L"Prend effet au prochain lancement.", L"Takes effect the next time you start the game."));
    else if (*pad) {
        wchar_t w[64] = L"";
        MultiByteToWideChar(CP_UTF8, 0, pad, -1, w, 63);
        _snwprintf(line, 159, T(L"Manette : %ls", L"Controller: %ls"), w);
    } else _snwprintf(line, 159, L"%ls", T(L"Aucune manette détectée : clavier", L"No controller found: keyboard"));
    line[159] = 0;
    say(2, white, L, PAGE_H - 62, R, PAGE_H - 36, DT_LEFT, line);
    say(2, grey, L, PAGE_H - 36, R, PAGE_H - 10, DT_LEFT,
        T(L"F1, M ou L3 + R3 : fermer     Flèches : choisir et changer     F11 : plein écran",
          L"F1, M or L3 + R3: close     Arrows: choose and change     F11: full screen"));
    GdiFlush();
}

/* ---- Direct3D ---- */

static const char kShader[] =
    "cbuffer C : register(b0) { float4 page; float dim; };\n"
    "Texture2D<float4> t : register(t0);\n"
    "float4 vs(uint i : SV_VertexID) : SV_Position { return float4(i == 1 ? 3 : -1, i == 2 ? -3 : 1, 0, 1); }\n"
    "float4 ps(float4 p : SV_Position) : SV_Target {\n"
    "  float2 q = p.xy - page.xy;\n"
    "  if (q.x < 0 || q.y < 0 || q.x >= page.z || q.y >= page.w) return float4(0, 0, 0, dim);\n"
    "  return float4(t.Load(int3(q, 0)).rgb, 1); }\n";

enum { RING = 4 };
static ID3D12RootSignature* s_root;
static ID3D12PipelineState* s_pso;
static DXGI_FORMAT s_pso_fmt;
static ID3D12DescriptorHeap* s_heap;
static ID3D12Resource *s_tex, *s_up[RING];
static uint8_t* s_up_at[RING];
static D3D12_RESOURCE_STATES s_tex_state;
static UINT s_pitch;

static ID3DBlob* compile(const char* entry, const char* target)
{
    ID3DBlob *code = NULL, *err = NULL;
    if (FAILED(D3DCompile(kShader, sizeof kShader - 1, "menu", NULL, NULL, entry, target, 0, 0, &code, &err)))
        fprintf(stderr, "[menu] shader: %s\n", err ? (const char*)err->GetBufferPointer() : "?");
    if (err) err->Release();
    return code;
}

static bool make_objects(ID3D12Device* dev, DXGI_FORMAT fmt)
{
    if (!s_tex) {
        const UINT w = PAGE_W * MAX_SCALE, h = PAGE_H * MAX_SCALE;
        D3D12_HEAP_PROPERTIES hp = {};
        hp.Type = D3D12_HEAP_TYPE_DEFAULT;
        D3D12_RESOURCE_DESC rd = {};
        rd.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        rd.Width = w; rd.Height = h; rd.DepthOrArraySize = 1; rd.MipLevels = 1;
        rd.Format = DXGI_FORMAT_B8G8R8A8_UNORM; rd.SampleDesc.Count = 1;
        s_tex_state = D3D12_RESOURCE_STATE_COPY_DEST;
        if (FAILED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, s_tex_state, NULL, IID_PPV_ARGS(&s_tex)))) return false;
        s_pitch = (w * 4 + 255) & ~255u;
        hp.Type = D3D12_HEAP_TYPE_UPLOAD;
        rd.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        rd.Width = (UINT64)s_pitch * h; rd.Height = 1; rd.Format = DXGI_FORMAT_UNKNOWN; rd.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        for (int i = 0; i < RING; i++)
            if (FAILED(dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd, D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&s_up[i]))) ||
                FAILED(s_up[i]->Map(0, NULL, (void**)&s_up_at[i]))) return false;
        D3D12_DESCRIPTOR_HEAP_DESC dh = {};
        dh.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; dh.NumDescriptors = 1; dh.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
        if (FAILED(dev->CreateDescriptorHeap(&dh, IID_PPV_ARGS(&s_heap)))) return false;
        dev->CreateShaderResourceView(s_tex, NULL, s_heap->GetCPUDescriptorHandleForHeapStart());

        D3D12_DESCRIPTOR_RANGE range = { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0 };
        D3D12_ROOT_PARAMETER rp[2] = {};
        rp[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        rp[0].Constants.Num32BitValues = 5;
        rp[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
        rp[1].DescriptorTable.NumDescriptorRanges = 1; rp[1].DescriptorTable.pDescriptorRanges = &range;
        D3D12_ROOT_SIGNATURE_DESC rs = { 2, rp, 0, NULL, D3D12_ROOT_SIGNATURE_FLAG_NONE };
        ID3DBlob *sig = NULL, *err = NULL;
        if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &sig, &err)) ||
            FAILED(dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&s_root)))) return false;
        sig->Release();
    }
    if (!s_pso || s_pso_fmt != fmt) {
        ID3DBlob *vs = compile("vs", "vs_5_0"), *ps = compile("ps", "ps_5_0");
        if (!vs || !ps) return false;
        D3D12_GRAPHICS_PIPELINE_STATE_DESC d = {};
        d.pRootSignature = s_root;
        d.VS = { vs->GetBufferPointer(), vs->GetBufferSize() };
        d.PS = { ps->GetBufferPointer(), ps->GetBufferSize() };
        D3D12_RENDER_TARGET_BLEND_DESC& b = d.BlendState.RenderTarget[0];
        b.BlendEnable = TRUE;
        b.SrcBlend = D3D12_BLEND_SRC_ALPHA; b.DestBlend = D3D12_BLEND_INV_SRC_ALPHA; b.BlendOp = D3D12_BLEND_OP_ADD;
        b.SrcBlendAlpha = D3D12_BLEND_ONE; b.DestBlendAlpha = D3D12_BLEND_ONE; b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
        b.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        d.SampleMask = ~0u;
        d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
        d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        d.NumRenderTargets = 1; d.RTVFormats[0] = fmt; d.SampleDesc.Count = 1;
        ID3D12PipelineState* p = NULL;   /* an older one may still be in flight: kept, this happens once */
        const HRESULT hr = dev->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&p));
        vs->Release(); ps->Release();
        if (FAILED(hr)) return false;
        s_pso = p; s_pso_fmt = fmt;
    }
    return true;
}

static void barrier(ID3D12GraphicsCommandList* l, D3D12_RESOURCE_STATES to)
{
    if (s_tex_state == to) return;
    D3D12_RESOURCE_BARRIER b = {};
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = s_tex;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = s_tex_state; b.Transition.StateAfter = to;
    l->ResourceBarrier(1, &b);
    s_tex_state = to;
}

/* Once per frame shown, from overlay.cpp: the keys, then the page when it is open. */
void p5_menu_draw(const rsx_overlay_frame* f)
{
    AcquireSRWLockExclusive(&s_lock);
    menu_keys();
    static int failed, last_k, ring; static char last_pad[64];
    static unsigned last_note, last_rev = ~0u;
    P5Trophy tr;
    const unsigned note = s_open || failed ? 0 : p5_trophy_notice(&tr);
    if ((!s_open && !note) || failed || f->api != RSX_OVERLAY_D3D12) { ReleaseSRWLockExclusive(&s_lock); return; }
    int k = (int)f->height < (int)f->width * 9 / 16 ? (int)f->height : (int)f->width * 9 / 16;
    if (k > 720 * MAX_SCALE) k = 720 * MAX_SCALE;
    if (k < 240) k = 240;
    const char* pad = cellPad_host_name();
    if (s_open && (last_rev != p5_trophies_rev() || !s_tr_n)) {
        last_rev = p5_trophies_rev();
        const int had = s_tr_n;
        s_tr_n = p5_trophies(&s_tr, &s_tr_got);
        if (s_tr_n || had) s_dirty = 1;
    }
    const bool repaint = s_dirty || note != last_note || k != last_k || strncmp(pad, last_pad, sizeof last_pad - 1);
    if (repaint) { paint(k, note ? &tr : NULL); s_dirty = 0; last_k = k; last_note = note; snprintf(last_pad, sizeof last_pad, "%s", pad); }
    ReleaseSRWLockExclusive(&s_lock);

    if (!s_bits || !make_objects((ID3D12Device*)f->device, (DXGI_FORMAT)f->format)) {
        failed = 1;
        fprintf(stderr, "[menu] cannot be drawn\n");
        return;
    }
    ID3D12GraphicsCommandList* l = (ID3D12GraphicsCommandList*)f->list;
    const int w = MulDiv(note ? NOTE_W : PAGE_W, k, 720), h = MulDiv(note ? NOTE_H : PAGE_H, k, 720), edge = MulDiv(24, k, 720);
    if (repaint) {
        ring = (ring + 1) % RING;
        for (int y = 0; y < h; y++) memcpy(s_up_at[ring] + (size_t)y * s_pitch, s_bits + (size_t)y * PAGE_W * MAX_SCALE, (size_t)w * 4);
        barrier(l, D3D12_RESOURCE_STATE_COPY_DEST);
        D3D12_TEXTURE_COPY_LOCATION to = {}, from = {};
        to.pResource = s_tex; to.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        from.pResource = s_up[ring]; from.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        from.PlacedFootprint.Footprint = { DXGI_FORMAT_B8G8R8A8_UNORM, PAGE_W * MAX_SCALE, PAGE_H * MAX_SCALE, 1, s_pitch };
        const D3D12_BOX part = { 0, 0, 0, (UINT)w, (UINT)h, 1 };
        l->CopyTextureRegion(&to, 0, 0, 0, &from, &part);
    }
    barrier(l, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    D3D12_CPU_DESCRIPTOR_HANDLE rt; rt.ptr = (SIZE_T)f->target;
    const D3D12_VIEWPORT vp = { 0, 0, (float)f->width, (float)f->height, 0, 1 };
    const D3D12_RECT sc = { 0, 0, (LONG)f->width, (LONG)f->height };
    const float page[5] = { (float)(note ? (int)f->width - w - edge : ((int)f->width - w) / 2), (float)(note ? edge : ((int)f->height - h) / 2),
                            (float)w, (float)h, note ? 0.f : 0.55f };
    l->OMSetRenderTargets(1, &rt, FALSE, NULL);
    l->RSSetViewports(1, &vp);
    l->RSSetScissorRects(1, &sc);
    l->SetGraphicsRootSignature(s_root);
    l->SetPipelineState(s_pso);
    l->SetDescriptorHeaps(1, &s_heap);
    l->SetGraphicsRoot32BitConstants(0, 5, page, 0);
    l->SetGraphicsRootDescriptorTable(1, s_heap->GetGPUDescriptorHandleForHeapStart());
    l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    l->DrawInstanced(3, 1, 0, 0);
}

static void start(const char*)
{
    s_fr = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_FRENCH;
    for (int i = 0; i < N_SET; i++) {
        const char* e = getenv(kSet[i].name);
        s_val[i] = e && *e ? -1 : kSet[i].def;
        for (int c = 0; e && c < kSet[i].n; c++) if (!strcmp(e, kSet[i].c[c].value)) s_val[i] = c;
        if (kSet[i].effect >= NOW_VOLUME) apply(i);
    }
    /* One player: whichever pad is touched plays, whatever number the system gave it. */
    cellPad_set_merge_host_pads(1);
    cellPad_set_filter(menu_filter);
}

static void poll(void)
{
    if (s_quit) { s_quit = 0; ps3_host_quit("menu"); }
}

struct p5_menu_init {
    p5_menu_init()
    {
        PortExtensionCallbacks c = {};
        c.start = start;
        c.frame_poll = poll;
        port_extension_register(&c);
    }
};
static p5_menu_init s_init;
#endif
