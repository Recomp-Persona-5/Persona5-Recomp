/* On-screen FPS + pipeline loading, F3 or the F1 menu to toggle, P5_OVERLAY=0 to start hidden.
 * Text is drawn as solid rectangles with ClearRenderTargetView: no shader, no
 * pipeline, no state of its own. */
#ifdef _WIN32
#include <windows.h>
#include <d3d12.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rsx_draw_engine.h"
extern "C" {
extern volatile int g_jql_active, g_rsx_vcache_off;
extern int g_rsx_vfetch_thread;
extern unsigned long long g_rsx_vfa_jobs, g_rsx_vfa_drains, g_rsx_vfa_own;
extern volatile unsigned g_rsx_pipe_asked, g_rsx_pipe_built;
extern volatile unsigned long long g_rsx_pipe_last_id[8];
extern volatile float g_rsx_pipe_last_ms[8];
extern unsigned long long g_jq_jobs, g_jq_ns;
}
#include "rsx_warmup.h"
#include "rsx_hud.h"
#include "menu.h"

static D3D12_RECT s_r[8192];
static int text(int n, int x, int y, int k, const char* s, int w, int h)
{
    for (; *s; s++, x += 6 * k) {
        int c = (unsigned char)*s; if (c < 32 || c > 126) c = '?';
        for (int r = 0; r < 7; r++) {
            unsigned b = rsx_hud_font5x7[c - 32][r];
            for (int i = 0; i < 5;) {
                if (!(b & (16u >> i))) { i++; continue; }
                int e = i; while (e < 5 && (b & (16u >> e))) e++;
                D3D12_RECT q = { x + i * k, y + r * k, x + e * k, y + (r + 1) * k };
                if (q.right <= w && q.bottom <= h && n < (int)(sizeof s_r / sizeof s_r[0])) s_r[n++] = q;
                i = e;
            }
        }
    }
    return n;
}

/* NVIDIA's driver (32.0.16.2147, RTX 5060 Ti) overruns its own stack and kills the
 * process (0xC0000409) when one clear carries more than 32 rectangles. */
static void fill(ID3D12GraphicsCommandList* l, D3D12_CPU_DESCRIPTOR_HANDLE rt, const float* colour, int n, const D3D12_RECT* r)
{
    for (int i = 0; i < n; i += 32) l->ClearRenderTargetView(rt, colour, (UINT)(n - i < 32 ? n - i : 32), r + i);
}

void p5_cadence_wait(void);   /* cadence.cpp */

static void hud(const rsx_overlay_frame* f)
{
    int& on = g_p5_hud;
    static int was = 0;
    const int key = p5_focused() && (GetAsyncKeyState(VK_F3) & 0x8000) != 0;
    if (key && !was) on = !on;
    was = key;

    static LARGE_INTEGER hz, t0, last; static unsigned frames; static float fps, worst, ms, jms, jn;
    static unsigned long long j0, n0;
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    if (!hz.QuadPart) { QueryPerformanceFrequency(&hz); t0 = last = now; }
    const float dt = (float)(now.QuadPart - last.QuadPart) * 1000.f / hz.QuadPart; last = now;
    static float w_acc; if (dt > w_acc) w_acc = dt;
    frames++;
    const float el = (float)(now.QuadPart - t0.QuadPart) / hz.QuadPart;
    if (el >= 0.5f) {
        fps = frames / el; ms = el * 1000.f / frames; worst = w_acc; w_acc = 0;
        jms = (float)(g_jq_ns - j0) / 1e6f / frames; jn = (float)(g_jq_jobs - n0) / frames; j0 = g_jq_ns; n0 = g_jq_jobs;
        frames = 0; t0 = now;
    }
    /* the pipeline part stays up for 4 s after the last build */
    static unsigned seen; static LARGE_INTEGER tp;
    const unsigned built = g_rsx_pipe_built, asked = g_rsx_pipe_asked;
    if (built != seen || asked != built) { seen = built; tp = now; }
    const int pipes = tp.QuadPart && (now.QuadPart - tp.QuadPart) < 4 * hz.QuadPart;
    if (f->api != RSX_OVERLAY_D3D12) return;
    /* The known shaders are built at start-up: a bar at the bottom until they are. */
    rsx_warmup_state ws;
    if (rsx_warmup_progress(&ws) && ws.running && ws.total) {
        ID3D12GraphicsCommandList* wl = (ID3D12GraphicsCommandList*)f->list;
        D3D12_CPU_DESCRIPTOR_HANDLE wr; wr.ptr = (SIZE_T)f->target;
        const int W = (int)f->width, H = (int)f->height, K = H >= 1000 ? 3 : 2;
        const float cb[4] = { 0.10f, 0.10f, 0.10f, 1 }, cr[4] = { 0.9f, 0.05f, 0.05f, 1 }, cw[4] = { 1, 1, 1, 1 };
        const int x0 = W / 4, x1 = W * 3 / 4, y0 = H * 9 / 10, y1 = y0 + 6 * K;
        const unsigned done = ws.built + ws.failed;
        D3D12_RECT a = { x0, y0, x1, y1 }, b = { x0, y0, x0 + (int)((long long)(x1 - x0) * (done < ws.total ? done : ws.total) / ws.total), y1 };
        wl->ClearRenderTargetView(wr, cb, 1, &a);
        if (b.right > b.left) wl->ClearRenderTargetView(wr, cr, 1, &b);
        char wt[64]; snprintf(wt, sizeof wt, p5_menu_french() ? "PREPARATION DES SHADERS %u/%u" : "PREPARING SHADERS %u/%u", done, ws.total);
        const int wn = text(0, x0, y0 - 10 * K, K, wt, W, H);
        fill(wl, wr, cw, wn, s_r);
    }
    /* Said for the first seconds only. */
    static const ULONGLONG shown = GetTickCount64();
    if (GetTickCount64() - shown < 12000) {
        const int K = f->height >= 1000 ? 3 : 2;
        const float cw[4] = { 1, 1, 1, 1 };
        const int n = text(0, 6 * K, (int)f->height - 14 * K, K, p5_menu_french() ? "F1 OU M : REGLAGES" : "F1 OR M: SETTINGS", (int)f->width, (int)f->height);
        D3D12_CPU_DESCRIPTOR_HANDLE rh; rh.ptr = (SIZE_T)f->target;
        fill((ID3D12GraphicsCommandList*)f->list, rh, cw, n, s_r);
    }
    if (!on) return;

    ID3D12GraphicsCommandList* l = (ID3D12GraphicsCommandList*)f->list;
    D3D12_CPU_DESCRIPTOR_HANDLE rt; rt.ptr = (SIZE_T)f->target;
    const int w = (int)f->width, h = (int)f->height, k = h >= 1000 ? 3 : 2, lh = 9 * k, m = 6 * k;
    const float bg[4] = { 0.03f, 0.03f, 0.03f, 1 }, white[4] = { 1, 1, 1, 1 }, red[4] = { 0.9f, 0.05f, 0.05f, 1 };
    const float good[4] = { 0.3f, 1, 0.4f, 1 }, mid[4] = { 1, 0.8f, 0.2f, 1 }, bad[4] = { 1, 0.3f, 0.3f, 1 };
    char t[96];
    const int rows = 2 + (pipes ? 5 : 0);
    D3D12_RECT box = { m, m, m + 34 * 6 * k, m + rows * lh + m };
    if (box.right > w) box.right = w;
    if (box.bottom > h) box.bottom = h;
    l->ClearRenderTargetView(rt, bg, 1, &box);
    D3D12_RECT bar = { m, m, m + k, box.bottom };
    l->ClearRenderTargetView(rt, red, 1, &bar);
    const int x = m + 3 * k; int y = m + 3 * k, n;
    snprintf(t, sizeof t, "FPS %.0f", fps);
    n = text(0, x, y, k, t, w, h);
    fill(l, rt, fps >= 29 ? good : fps >= 20 ? mid : bad, n, s_r);
    snprintf(t, sizeof t, "%.1f ms  max %.0f", ms, worst);
    n = text(0, x + 9 * 6 * k, y, k, t, w, h); y += lh;
    snprintf(t, sizeof t, "SPU %.0f jobs %.1f ms x%d%s", jn, jms, g_jql_active > 99 ? 0 : g_jql_active, g_rsx_vfetch_thread > 2 ? " S3" : g_rsx_vfetch_thread > 1 ? " S2" : g_rsx_vfetch_thread > 0 ? " S1" : "");
    n = text(n, x, y, k, t, w, h); y += lh;
    fill(l, rt, white, n, s_r);
    if (pipes) {
        const unsigned left = asked > built ? asked - built : 0;
        snprintf(t, sizeof t, left ? p5_menu_french() ? "PIPELINES %u/%u (%u en cours)" : "PIPELINES %u/%u (%u to go)" : "PIPELINES %u/%u OK", built, asked, left);
        n = text(0, x, y, k, t, w, h); y += lh;
        fill(l, rt, left ? mid : good, n, s_r);
        n = 0;
        for (unsigned i = 0; i < 4 && i < built; i++) {
            const unsigned q = (built - 1 - i) & 7u;
            snprintf(t, sizeof t, " %016llx %4.0f ms", (unsigned long long)g_rsx_pipe_last_id[q], g_rsx_pipe_last_ms[q]);
            n = text(n, x, y, k, t, w, h); y += lh;
        }
        if (n) fill(l, rt, white, n, s_r);
    }
}
static void draw(const rsx_overlay_frame* f, void*)
{
    p5_cadence_wait();   /* called for every frame shown */
    hud(f);
    p5_menu_draw(f);
}
struct p5_overlay_init { p5_overlay_init() { rsx_overlay_set(draw, 0); } };
static p5_overlay_init s_init;
#endif
