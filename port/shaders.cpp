/* Persona5Recomp.exe --shaders <PS3.CPK> <EBOOT.elf>: compiles every shader of the game once, for installer.ps1.
 *
 * Without it each one is compiled when a scene first draws it, and the picture stops meanwhile (0.9 s measured on
 * entering Yongen-Jaya). The game's engine keeps its whole collection in GFDPS3PRESET.GSC, in PS3.CPK, and a few in the
 * executable: CGB programs, whose header holds all the translation needs. Nothing of it is distributed: it is read on
 * the player's own disc. What is already in PS3RECOMP_DXBC_CACHE is kept, so a second run is short. */
#ifdef _WIN32
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>
#include "rsx_draw_engine.h"
extern "C" void rsx_dxbc_cache_index(const char* dir);

namespace {
using Bytes = std::vector<uint8_t>;

uint32_t be16(const uint8_t* p) { return p[0] << 8 | p[1]; }
uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
uint64_t be64(const uint8_t* p) { return (uint64_t)be32(p) << 32 | be32(p + 4); }
uint32_t le32(const uint8_t* p) { return (uint32_t)p[3] << 24 | p[2] << 16 | p[1] << 8 | p[0]; }

bool read_at(FILE* f, uint64_t at, size_t n, Bytes& out)
{
    out.resize(n);
    return _fseeki64(f, (long long)at, SEEK_SET) == 0 && fread(out.data(), 1, n, f) == n;
}

/* A CRI @UTF table: the value of `column` in `row`, a number, or a string through `text`. */
struct Table {
    Bytes b;
    uint32_t rows = 0, rows_at = 0, strings = 0, row_size = 0, columns = 0;
    bool open(FILE* f, uint64_t at)
    {
        Bytes h;
        if (!read_at(f, at, 16, h)) return false;
        const uint32_t n = le32(&h[8]);
        if (n < 32 || n > 64u << 20 || !read_at(f, at + 16, n, b)) return false;
        if (memcmp(b.data(), "@UTF", 4)) {
            uint32_t k = 0x655F;
            for (auto& c : b) { c ^= (uint8_t)k; k *= 0x4115; }
            if (memcmp(b.data(), "@UTF", 4)) return false;
        }
        rows_at = 8 + be32(&b[8]); strings = 8 + be32(&b[12]);
        columns = be16(&b[24]); row_size = be16(&b[26]); rows = be32(&b[28]);
        return rows_at <= b.size() && strings < b.size() && (uint64_t)rows_at + (uint64_t)rows * row_size <= b.size();
    }
    const char* string(uint32_t o) const { return (uint64_t)strings + o < b.size() ? (const char*)&b[strings + o] : ""; }
    uint64_t get(uint32_t row, const char* column, const char** text = nullptr) const
    {
        static const uint8_t size[16] = { 1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 4, 8, 0, 0, 0, 0 };
        size_t p = 32, q = rows_at + (size_t)row * row_size;
        for (uint32_t c = 0; c < columns; c++) {
            if (p + 13 > b.size()) return 0;
            uint8_t t = b[p++];
            if (!t) { p += 3; t = b[p++]; }
            const char* name = string(be32(&b[p])); p += 4;
            const uint8_t n = size[t & 15];
            const uint8_t* v = nullptr;
            if ((t & 0xF0) == 0x30) { v = &b[p]; p += n; }
            else if ((t & 0xF0) == 0x50) { v = &b[q]; q += n; }
            if (strcmp(name, column)) continue;
            if (!v || v + n > b.data() + b.size()) return 0;
            if ((t & 15) == 10) { if (text) *text = string(be32(v)); return 0; }
            return n == 8 ? be64(v) : n == 4 ? be32(v) : n == 2 ? be16(v) : *v;
        }
        return 0;
    }
};

/* CRILAYLA: LZ77 written backwards, behind 256 bytes as they are. */
bool unpack(const Bytes& in, Bytes& out)
{
    if (in.size() < 16 + 256 || memcmp(in.data(), "CRILAYLA", 8)) { out = in; return true; }
    const size_t size = le32(&in[8]), body = le32(&in[12]);
    if (size > 256u << 20 || 16 + body + 256 > in.size()) return false;
    out.assign(size + 256, 0);
    memcpy(out.data(), &in[16 + body], 256);
    size_t at = 16 + body;
    uint32_t pool = 0, left = 0;
    bool ok = true;
    auto bits = [&](uint32_t n) {
        uint32_t v = 0;
        while (n) {
            if (!left) { if (at <= 16) { ok = false; return 0u; } pool = in[--at]; left = 8; }
            const uint32_t t = left < n ? left : n;
            v = v << t | (pool >> (left - t) & ((1u << t) - 1));
            left -= t; n -= t;
        }
        return v;
    };
    static const uint32_t step[4] = { 2, 3, 5, 8 };
    size_t w = out.size();
    while (w > 256 && ok) {
        if (!bits(1)) { out[--w] = (uint8_t)bits(8); continue; }
        const size_t back = bits(13) + 3;
        uint32_t len = 3, t = 0;
        for (int i = 0;; i++) {
            const uint32_t n = step[i < 3 ? i : 3];
            t = bits(n); len += t;
            if (!ok || t != (1u << n) - 1) break;
        }
        while (len-- && w > 256) { if (w - 1 + back >= out.size()) return false; out[w - 1] = out[w - 1 + back]; w--; }
    }
    return ok;
}

/* The texture units a fragment program samples. Its words lie in memory with their halves swapped. */
uint32_t fragment_units(const uint8_t* p, uint32_t n)
{
    uint32_t units = 0;
    for (uint32_t z = 0; z + 16 <= n;) {
        uint32_t w[4];
        for (int i = 0; i < 4; i++) w[i] = be16(p + z + i * 4 + 2) << 16 | be16(p + z + i * 4);
        const uint32_t op = w[0] >> 24 & 0x3F;
        if (op == 0x17 || op == 0x18 || op == 0x19 || op == 0x1B || op == 0x2F || op == 0x31 || op == 0x33) units |= 1u << (w[0] >> 17 & 15);
        const bool constant = (w[1] & 3) == 2 || (w[2] & 3) == 2 || (w[3] & 3) == 2;
        z += constant ? 32 : 16;
        if (w[0] & 1) break;
    }
    return units;
}

struct Job { std::string text; int fragment; float scale; };
std::deque<Job> jobs;
std::mutex lock;
std::condition_variable more, room;
bool finished;
std::atomic<int> compiled, kept, failed;

void worker()
{
    for (;;) {
        Job j;
        {
            std::unique_lock<std::mutex> l(lock);
            more.wait(l, [] { return finished || !jobs.empty(); });
            if (jobs.empty()) return;
            j = std::move(jobs.front());
            jobs.pop_front();
        }
        room.notify_one();
        const int r = rsx_d3d12_engine_precompile(j.text.c_str(), j.fragment, j.scale);
        (r > 0 ? compiled : r == 0 ? kept : failed)++;
    }
}

std::unordered_set<std::string> seen;
void add(const char* text, int fragment)
{
    if (!text) { failed++; return; }
    if (!seen.insert((fragment ? "f" : "v") + std::string(text)).second) return;
    /* A program that reads its place on the screen has a text of its own at each resolution of the settings. */
    static const float scales[] = { 1.0f, 1.5f, 2.0f, 3.0f };
    for (float s : scales) {
        if (s != 1.0f && (!fragment || !strstr(text, "input.position"))) break;
        std::unique_lock<std::mutex> l(lock);
        room.wait(l, [] { return jobs.size() < 64; });
        jobs.push_back({ text, fragment, s });
        l.unlock();
        more.notify_one();
    }
}

void programs(const Bytes& d, double from, double to)
{
    static const uint8_t shadow[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4 };
    int percent = -1;
    for (size_t a = 0; a + 32 < d.size(); a++) {
        const uint8_t* h = (const uint8_t*)memchr(&d[a], 'C', d.size() - 32 - a);
        if (!h) break;
        a = h - d.data();
        if (memcmp(h, "CGB", 4)) continue;
        const uint32_t size = be16(h + 8);
        if (!size || (size & 15) || a + 32 + size > d.size() || h[11] != 3) continue;
        const uint8_t* code = h + 32;
        /* +24: a fragment program's control word, in two halves; a vertex program has its input mask at +12. */
        const uint32_t control = be32(h + 24) | be32(h + 28);
        if (control) {
            const uint32_t units = fragment_units(code, size), sh = (units & 0xC00) == 0xC00 ? 0xC00u : 0u;
            add(rsx_draw_engine_program_text(1, code, size, control, 0, sh, shadow), 1);
            /* Unit 3, the reflection, holds a flat picture or a cube depending on the model. */
            if (units & 8) add(rsx_draw_engine_program_text(1, code, size, control, 8, sh, shadow), 1);
        } else
            add(rsx_draw_engine_program_text(0, code, size, be16(h + 12), 0, 0, nullptr), 0);
        const int now = (int)((from + (to - from) * a / d.size()) * 100);
        if (now != percent) { percent = now; printf("shaders %d\n", now); fflush(stdout); }
    }
}
}  // namespace

int p5_prepare_shaders(const char* cpk, const char* elf)
{
    FILE* f = fopen(cpk, "rb");
    Table head, toc;
    Bytes packed, preset, exe;
    if (!f || !head.open(f, 0)) { fprintf(stderr, "shaders: %s cannot be read\n", cpk); return 1; }
    const uint64_t at = head.get(0, "TocOffset"), content = head.get(0, "ContentOffset");
    if (!at || !toc.open(f, at)) { fprintf(stderr, "shaders: no table in %s\n", cpk); return 1; }
    for (uint32_t i = 0; i < toc.rows && preset.empty(); i++) {
        const char* name = "";
        toc.get(i, "FileName", &name);
        if (_stricmp(name, "GFDPS3PRESET.GSC")) continue;
        if (!read_at(f, toc.get(i, "FileOffset") + (at < content ? at : content), (size_t)toc.get(i, "FileSize"), packed) || !unpack(packed, preset)) break;
    }
    fclose(f);
    if (preset.empty()) { fprintf(stderr, "shaders: GFDPS3PRESET.GSC not found\n"); return 1; }
    if (FILE* e = fopen(elf, "rb")) {
        _fseeki64(e, 0, SEEK_END);
        const long long n = _ftelli64(e);
        if (n > 0 && !read_at(e, 0, (size_t)n, exe)) exe.clear();
        fclose(e);
    }
    unsigned n = std::thread::hardware_concurrency();
    n = n > 2 ? n - 1 : 1;
    std::vector<std::thread> pool;
    for (unsigned i = 0; i < n; i++) pool.emplace_back(worker);
    programs(exe, 0, 0.01);
    programs(preset, 0.01, 1);
    { std::lock_guard<std::mutex> l(lock); finished = true; }
    more.notify_all();
    for (auto& t : pool) t.join();
    printf("shaders: %d programs, %d compiled, %d already there or the same, %d failed\n", (int)seen.size(), (int)compiled, (int)kept, (int)failed);
    if (const char* dir = getenv("PS3RECOMP_DXBC_CACHE")) if (*dir) rsx_dxbc_cache_index(dir);
    return compiled + kept ? 0 : 1;
}
#endif
