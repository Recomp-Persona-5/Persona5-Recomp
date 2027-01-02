/* P5_AUTOBOOT (default on, 0 = off): from launch straight to the title screen.
 * Answers "No" to Thieves Guild, then skips the logos, the 20th anniversary
 * card and the opening movie with START until the 3D title scene runs (it is
 * the first one with hundreds of SPU jobs a frame), presses START once there to
 * open the main menu, and then never presses again. P5_AUTOBOOT_AT=<s>: seconds before the first press. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <string.h>
extern volatile unsigned g_rsx_frame_draws;
extern uint32_t g_rsx_engine_frame;
extern unsigned long long g_jq_jobs;
extern volatile int g_p5_title, g_jq_dump_now;
#include "rsx_warmup.h"
static double now_s(void);
extern volatile int g_p5_key;
/* P5_ROUTE=<steps, separated by commas>: once P5_AUTOLOAD is through, plays them, so a test
 * needs nobody at the keyboard. U8 D1 L4 R1.5: the left stick that way for so many
 * seconds; z, s: CROSS, START; w5: wait; F4, F5, F9, F11: as those keys. <steps>*<n>
 * repeats the one step. */
static unsigned route(void)
{
    static const char* p; static double end, press; static unsigned hold; static int again = -1;
    if (!p) { p = getenv("P5_ROUTE"); if (!p) p = ""; else fprintf(stderr, "[route] %s\n", p); }
    const double t = now_s();
    if (t < end) return t < press ? hold : 0;
    if (!*p) return 0;
    const char k = *p; char* e = (char*)p + 1;
    const double v = strtod(p + 1, &e);
    hold = 0; press = end = t;
    static const char dirs[] = "UDLR"; const char* d = strchr(dirs, k);
    if (d && k) { hold = 0x10000u | (unsigned)(d - dirs) << 17; press = end = t + v; }
    else if (k == 'z' || k == 's') { hold = k == 'z' ? 0x4000u : 0x0008u; press = t + 0.12; end = t + 1.2; }
    else if (k == 'w') end = t + v;
    else if (k == 'F') { g_p5_key = (int)v; end = t + 0.5; }
    if (again < 0) fprintf(stderr, "[route] %.1f: %.*s\n", t - (long)(t / 10000) * 10000.0, (int)(e - p), p);
    if (*e == '*') { char* r; const long n = strtol(e + 1, &r, 10); if (again < 0) again = (int)n; if (--again > 0) return hold; again = -1; e = r; }
    while (*e == ',') e++;
    p = e;
    return hold;
}
static double now_s(void) { struct timespec t; timespec_get(&t, TIME_UTC); return (double)t.tv_sec + t.tv_nsec * 1e-9; }
/* The buttons to hold now: (DIGITAL2 << 8) | DIGITAL1. */
unsigned p5_autoboot_buttons(void)
{
    static int on = -1; static double t0, at; static uint32_t f0; static unsigned long long j0; static int busy; static unsigned last_draws; static double title;
    static int loaded; if (loaded) return route();
    if (on == 0) return 0;
    if (on < 0) { const char* e = getenv("P5_AUTOBOOT"); on = !(e && *e == '0'); if (!on) return 0;
        e = getenv("P5_AUTOBOOT_AT"); at = e ? atof(e) : 1e9; t0 = now_s(); }
    const double t = now_s() - t0;
    if (title > 0) {                             /* on the title: one START, then hands off */
        const double q = t - title;
        /* P5_AUTOLOAD=1: on to the first save, START through its films and scenes, for tests */
        static int load = -1;
        if (load < 0) { const char* e = getenv("P5_AUTOLOAD"); load = e && *e == '1'; }
        if (load && q > 5.5) {
            static const double x[] = { 8, 12, 14.5, 46, 48 };
            for (unsigned i = 0; i < sizeof x / sizeof *x; i++) if (q >= x[i] && q < x[i] + 0.15) return 0x4000;
            if (q > 21 && q < 42) { const double r = (q - 21) - 1.1 * (int)((q - 21) / 1.1); return r < 0.15 ? 0x0008 : 0; }
            if (q > 49) { on = 0; loaded = 1; fprintf(stderr, "[autoboot] save loaded\n"); }
            return 0;
        }
        if (q > 5.5) { on = 0; fprintf(stderr, "[autoboot] done\n"); }
        return q >= 5.0 && q < 5.2 ? 0x0008 : 0;
    }
    const uint32_t f = g_rsx_engine_frame;
    if (f != f0) {
        const double jobs = (double)(g_jq_jobs - j0) / (f - f0);
        const unsigned d = g_rsx_frame_draws;
        if (d != last_draws && (d > last_draws + 1 || last_draws > d + 1)) { fprintf(stderr, "[autoboot] t=%.2f frame %u: %u draws, %.0f jobs\n", t, f, d, jobs); last_draws = d; }
        { rsx_warmup_state ws; const int warming = rsx_warmup_progress(&ws) && ws.running;
          /* a slow disk may hold the warm-up for minutes: after 8 s with nothing built, go on without it */
          if (at > 1e8 && d >= 16 && t > 1.0 && (!warming || (t > 8.0 && !ws.built))) at = t + 0.8; }   /* the first screen with the question on it */
        busy = jobs > 100.0 ? busy + 1 : 0;
        f0 = f; j0 = g_jq_jobs;
        if (busy >= 5) { title = t; g_p5_title = 1; fprintf(stderr, "[autoboot] title scene reached at t=%.1f s\n", t); return 0; }
    }
    if (t > 180.0) { on = 0; return 0; }
    const double p = t - at;
    if (p < 0) return 0;
    if (p < 0.15) return 0x0040;                 /* DOWN: "No" */
    if (p >= 0.6 && p < 0.8) return 0x4000;      /* CROSS */
    if (p >= 2.6) {                              /* CROSS for "Next", START for the logos and the movie: the */
        const double q = p - 2.6;                /* game's animations follow its frame rate, so keep trying both */
        if (q - 0.6 * (int)(q / 0.6) < 0.15) return (int)(q / 0.6) & 1 ? 0x0008 : 0x4000;
    }
    return 0;
}
