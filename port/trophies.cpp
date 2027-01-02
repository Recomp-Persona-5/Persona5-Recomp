/* The game's trophies. The toolkit reads the list on the player's disc and keeps what is unlocked in gamedata/trophies;
 * this file shows each new one (menu.cpp draws it) and reports it to RecompLauncher when the game was started from it.
 *
 * RecompLauncher's side is its public channel (github.com/elripalda/RecompAchievements, docs/SPEC.md): one JSON object
 * per line on the pipe named by RL_SESSION. Trophy 9 is the event "trophy_9", which recomplauncher.json gives a title.
 * Nothing leaves the PC from here, and without RL_SESSION nothing is sent at all. */
#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "port_extension.h"
#include "trophy_host.h"
#include "trophies.h"

extern "C" void (*g_savedata_loaded)(void);   /* cellSaveData.c */

static SRWLOCK s_lock = SRWLOCK_INIT;

/* ---- the list ---- */

static volatile LONG s_rev;
unsigned p5_trophies_rev(void) { return (unsigned)s_rev; }

static void wide(wchar_t* to, int n, const char* from)
{
    to[0] = 0;
    if (!MultiByteToWideChar(CP_UTF8, 0, from, -1, to, n)) to[n - 1] = 0;   /* too long: cut */
    for (; *to; to++) if (*to == L'\n' || *to == L'\r') *to = L' ';
}

int p5_trophies(const P5Trophy** list, int* unlocked)
{
    static P5Trophy t[TROPHY_PACK_MAX];
    static TrophyUnlocks u;
    TrophyPack* pack = NULL;
    int n = 0;
    *list = t; *unlocked = 0;
    if (trophy_host_snapshot(&pack, &u) != 0 || !pack) return 0;
    for (int i = 0; i < pack->end && i < TROPHY_PACK_MAX; i++) {
        const TrophyPackTrophy* p = trophy_pack_trophy(pack, i);
        if (!p) continue;
        P5Trophy& o = t[n++];
        o.id = i; o.grade = p->grade; o.hidden = p->hidden; o.unlocked = u.unlocked[i];
        wide(o.name, 128, p->name);
        wide(o.detail, 256, p->detail);
        *unlocked += o.unlocked;
    }
    trophy_pack_free(pack);
    return n;
}

/* ---- the notice ---- */

enum { NOTICES = 8, NOTICE_MS = 6000 };
static P5Trophy s_notice[NOTICES];
static unsigned s_put, s_got;     /* notices queued, and finished */
static ULONGLONG s_until;

unsigned p5_trophy_notice(P5Trophy* out)
{
    AcquireSRWLockExclusive(&s_lock);
    const ULONGLONG now = GetTickCount64();
    if (s_until && now >= s_until) { s_until = 0; s_got++; }
    unsigned id = 0;
    if (s_got != s_put) {
        if (!s_until) s_until = now + NOTICE_MS;
        *out = s_notice[s_got % NOTICES];
        id = s_got + 1;
    }
    ReleaseSRWLockExclusive(&s_lock);
    return id;
}

/* ---- RecompLauncher ---- */

enum { LINES = 256 };
static char s_line[LINES][80];
static unsigned s_lput, s_lgot;
static HANDLE s_wake;             /* NULL: not started from RecompLauncher */
static volatile LONG s_quiet;     /* it shows the notices itself */
static volatile LONG s_live[TROPHY_PACK_MAX];   /* unlocked in this session */

static void tell(const char* fmt, int id)
{
    if (!s_wake) return;
    AcquireSRWLockExclusive(&s_lock);
    if (s_lput - s_lgot < LINES) {
        static const ULONGLONG t0 = GetTickCount64();
        char* l = s_line[s_lput++ % LINES];
        const unsigned long long frame = (GetTickCount64() - t0) * 60 / 1000;
        if (id >= 0) snprintf(l, sizeof s_line[0], fmt, id, frame);
        else snprintf(l, sizeof s_line[0], fmt, frame);
    }
    ReleaseSRWLockExclusive(&s_lock);
    SetEvent(s_wake);
}

/* What fits now, from `off` on: writes never wait, since the launcher may be writing to us at the same moment.
 * False when the pipe is broken. */
static bool put(HANDLE h, const char* s, unsigned& off)
{
    DWORD w = 0;
    if (!WriteFile(h, s + off, (DWORD)strlen(s) - off, &w, NULL)) return false;
    off += w;
    return true;
}

/* Only "quiet" matters here: of each line the first characters are enough. */
static bool hear(HANDLE h, char* head, unsigned& n)
{
    char b[4096];
    DWORD left = 0, got = 0;
    while (PeekNamedPipe(h, NULL, 0, NULL, &left, NULL)) {
        if (!left) return true;
        if (!ReadFile(h, b, left < sizeof b ? left : (DWORD)sizeof b, &got, NULL)) return false;
        for (DWORD i = 0; i < got; i++) {
            if (b[i] == '\n') {
                head[n] = 0; n = 0;
                if (strstr(head, "\"t\":\"quiet\"")) InterlockedExchange(&s_quiet, 1);
            } else if (b[i] != ' ' && n < 63) head[n++] = b[i];
        }
    }
    return false;
}

static DWORD WINAPI talk(void* arg)
{
    const char* path = (const char*)arg;
    HANDLE h = INVALID_HANDLE_VALUE;
    char head[64]; unsigned n = 0;
    char l[96]; unsigned off = 0;    /* the line going out, and how much of it has gone */
    bool told = false, hello = false;
    for (;;) {
        WaitForSingleObject(s_wake, h == INVALID_HANDLE_VALUE ? 2000 : 100);
        if (h == INVALID_HANDLE_VALUE) {
            h = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
            if (h == INVALID_HANDLE_VALUE) continue;
            DWORD mode = PIPE_READMODE_BYTE | PIPE_NOWAIT;
            SetNamedPipeHandleState(h, &mode, NULL, NULL);
            n = off = 0;
            hello = true;
            fprintf(stderr, "[trophies] connected to RecompLauncher\n");
        }
        if (!told) {   /* what was unlocked before this session, once the game has registered its list */
            static TrophyUnlocks u;
            if (trophy_host_snapshot(NULL, &u) == 0) {
                told = true;
                for (int i = 1; i < TROPHY_PACK_MAX; i++)
                    if (u.unlocked[i] && !s_live[i]) tell("{\"t\":\"event\",\"name\":\"trophy_%d\",\"frame\":%llu,\"earlier\":true}\n", i);
            }
        }
        bool ok = true;
        for (;;) {
            l[0] = 0;
            if (hello) strcpy(l, "{\"t\":\"hello\",\"sdk\":1,\"console\":\"ps3\",\"memory\":false,\"game\":\"persona5-recomp\"}\n");
            else {
                AcquireSRWLockShared(&s_lock);
                if (s_lgot != s_lput) memcpy(l, s_line[s_lgot % LINES], sizeof s_line[0]);
                ReleaseSRWLockShared(&s_lock);
            }
            if (!*l || !(ok = put(h, l, off)) || off < strlen(l)) break;   /* the rest later; after a break, the whole line again */
            off = 0;
            if (hello) { hello = false; continue; }
            AcquireSRWLockExclusive(&s_lock);
            s_lgot++;
            ReleaseSRWLockExclusive(&s_lock);
        }
        if (ok && hear(h, head, n)) continue;
        CloseHandle(h);
        h = INVALID_HANDLE_VALUE;
        InterlockedExchange(&s_quiet, 0);
    }
}

static void save_loaded(void) { tell("{\"t\":\"save_loaded\",\"frame\":%llu}\n", -1); }

/* ---- a new trophy ---- */

static void unlocked(const TrophyUnlockEvent* e, void*)
{
    if (!e->preview && e->id >= 0 && e->id < TROPHY_PACK_MAX) InterlockedExchange(&s_live[e->id], 1);
    /* The platinum is not in RecompLauncher's list, which has its own word for a finished one: always shown here. */
    if (!e->preview && e->grade != 'P') tell("{\"t\":\"event\",\"name\":\"trophy_%d\",\"frame\":%llu}\n", e->id);
    AcquireSRWLockExclusive(&s_lock);
    if ((!s_quiet || e->grade == 'P' || e->preview) && s_put - s_got < NOTICES) {
        P5Trophy& t = s_notice[s_put % NOTICES];
        t.id = e->id; t.grade = e->grade; t.hidden = false; t.unlocked = true;
        wide(t.name, 128, e->name);
        wide(t.detail, 256, e->detail);
        s_put++;
    }
    ReleaseSRWLockExclusive(&s_lock);
    InterlockedIncrement(&s_rev);
}

static void start(const char*)
{
    trophy_host_set_listener(unlocked, NULL);
    static char path[300];
    const char* s = getenv("RL_SESSION");
    if (!s || !*s || *s == '/' || !strncmp(s, "tcp:", 4)) return;
    snprintf(path, sizeof path, "%s%s", strncmp(s, "\\\\.\\pipe\\", 9) ? "\\\\.\\pipe\\" : "", s);
    s_wake = CreateEventA(NULL, FALSE, TRUE, NULL);
    if (!s_wake) return;
    g_savedata_loaded = save_loaded;
    HANDLE t = CreateThread(NULL, 0, talk, path, 0, NULL);
    if (t) CloseHandle(t);
}

struct p5_trophies_init {
    p5_trophies_init()
    {
        PortExtensionCallbacks c = {};
        c.start = start;
        port_extension_register(&c);
    }
};
static p5_trophies_init s_init;
#endif
