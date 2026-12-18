/* The translated game modules are compiled at run time, in memory, with TinyCC (host libtcc library, LGPL): the game's C code (gen/<module>.c, written on
 * the player's machine from their own copy) is never compiled ahead of time nor shipped. The first start compiles the ~30 modules (~2.3 s) and
 * keeps the objects in a host-specific cache directory; later starts only link them. The module table (GenModule) is built from each module's symbols
 * (NAME_fns, NAME_gp...) and from gen/modulos.tsv (name <tab> path on the disc). */
#include "hle.h"
#include "util.h"
#include "gameid.h"
#include "xxh.h"
#include <stdio.h>
#include <string.h>
#include "platform_library.h"
#include "platform_jit.h"
#include <chrono>
#include <cstdlib>
#include <vector>
#include <string>
#include <deque>

namespace jp = tf::platform::jit;
namespace fs = std::filesystem;

struct TCCState;
static struct {
    tf::platform::Library h;
    TCCState *(*nw)(void); void (*del)(TCCState *); void (*libpath)(TCCState *, const char *); void (*errf)(TCCState *, void *, void (*)(void *, const char *));
    void (*opts)(TCCState *, const char *); int (*inc)(TCCState *, const char *); void (*def)(TCCState *, const char *, const char *); int (*otype)(TCCState *, int);
    int (*cstr)(TCCState *, const char *); int (*addsym)(TCCState *, const char *, const void *); int (*reloc)(TCCState *, void *); void *(*getsym)(TCCState *, const char *);
    int (*addfile)(TCCState *, const char *); int (*outfile)(TCCState *, const char *);
} T;
static std::vector<GenModule> g_jit; static std::deque<std::string> g_names; static bool g_jit_on;
extern "C" uint32_t g_trace[1024]; extern "C" uint32_t g_trace_i, g_watch, g_watch_val;
extern "C" void psp_watch_hit(uint32_t, uint32_t, uint32_t);
extern "C" void tf_ftrace(uint32_t, CPU *); extern "C" void tf_wlog(uint32_t, uint32_t, int);

/* o TinyCC nao tem estas funcoes embutidas do GCC / de math.h: o codigo gerado as chama por nome */
extern "C" {
static unsigned jit_clz(unsigned v) { return v ? (unsigned)__builtin_clz(v) : 32u; }
static uint32_t jit_bswap32(uint32_t v) { return __builtin_bswap32(v); }
static int jit_isunordered(double a, double b) { return a != a || b != b; }
static double jit_nearbyint(double x) { if (!(__builtin_fabs(x) < 4503599627370496.0)) return x; double r = (double)(long long)x, d = x - r; if (d > 0.5 || (d == 0.5 && ((long long)r & 1))) r += 1.0; else if (d < -0.5 || (d == -0.5 && ((long long)r & 1))) r -= 1.0; return r; }
static float jit_sqrtf(float x) { return __builtin_sqrtf(x); }   /* sqrtss */
static double jit_floor(double x) { if (!(__builtin_fabs(x) < 4503599627370496.0)) return x; double r = (double)(long long)x; return r > x ? r - 1.0 : r; }
static double jit_ceil(double x) { if (!(__builtin_fabs(x) < 4503599627370496.0)) return x; double r = (double)(long long)x; return r < x ? r + 1.0 : r; }
static double jit_trunc(double x) { if (!(__builtin_fabs(x) < 4503599627370496.0)) return x; return (double)(long long)x; }
}
static bool load_tcc(const fs::path &library) {
    if (!T.h.open(library)) return false;
#define L_(f, n) T.f = reinterpret_cast<decltype(T.f)>(T.h.symbol(n)); if (!T.f) { T.h.close(); return false; }
    L_(nw, "tcc_new") L_(del, "tcc_delete") L_(libpath, "tcc_set_lib_path") L_(errf, "tcc_set_error_func") L_(opts, "tcc_set_options") L_(inc, "tcc_add_include_path")
    L_(def, "tcc_define_symbol") L_(otype, "tcc_set_output_type") L_(cstr, "tcc_compile_string") L_(addsym, "tcc_add_symbol") L_(reloc, "tcc_relocate") L_(getsym, "tcc_get_symbol")
    L_(addfile, "tcc_add_file") L_(outfile, "tcc_output_file")
#undef L_
    // Compiled code may refer to this library for the lifetime of the process.
    T.h.keep_loaded();
    return true;
}
static void tcc_error(void *, const char *m) { fprintf(stderr, "[jit] %s\n", m); }
static void jit_selftest(void);
static void add_symbols(TCCState *s) {   /* runtime functions and variables the generated code calls by name */
    T.addsym(s, "psp_call", (const void *)psp_call); T.addsym(s, "psp_hook", (const void *)psp_hook); T.addsym(s, "psp_watch_hit", (const void *)psp_watch_hit);
    T.addsym(s, "vfpu_exec", (const void *)vfpu_exec); T.addsym(s, "psp_break", (const void *)psp_break); T.addsym(s, "psp_syscall", (const void *)psp_syscall);
    T.addsym(s, "__builtin_clz", (const void *)jit_clz); T.addsym(s, "__builtin_bswap32", (const void *)jit_bswap32); T.addsym(s, "isunordered", (const void *)jit_isunordered);
    T.addsym(s, "tf_nearbyint", (const void *)jit_nearbyint); T.addsym(s, "tf_sqrtf", (const void *)jit_sqrtf); T.addsym(s, "tf_floor", (const void *)jit_floor); T.addsym(s, "tf_trunc", (const void *)jit_trunc); T.addsym(s, "tf_ceil", (const void *)jit_ceil);
    T.addsym(s, "psp_unimpl", (const void *)psp_unimpl);
    T.addsym(s, "tf_ftrace", (const void *)tf_ftrace); T.addsym(s, "tf_wlog", (const void *)tf_wlog); T.addsym(s, "g_trace", g_trace); T.addsym(s, "g_trace_i", &g_trace_i);
    T.addsym(s, "g_watch", &g_watch); T.addsym(s, "g_watch_val", &g_watch_val); T.addsym(s, "g_hookbm", &g_hookbm); T.addsym(s, "g_hook_any", &g_hook_any);
}
static void configure_tcc(TCCState* s, const fs::path& dir, const std::string& include, int type) {
    T.errf(s, nullptr, tcc_error);
    T.libpath(s, jp::tcc_path(dir).c_str());
#ifdef __linux__
    // TinyCC's Linux installation relies on libc for the standard C headers.
    T.opts(s, "-w");
#else
    T.opts(s, "-w -nostdinc");
#endif
    T.inc(s, include.c_str());
    T.inc(s, jp::tcc_path(dir / "include").c_str());
    T.otype(s, type);
}

bool jit_init(void) {
    const auto root = jp::host_path(exe_dir());
    const auto tccdir = jp::env_path("TF_JIT_TCC", root / "tcc");
    const auto gen = jp::env_path("TF_JIT_GEN", jp::host_path(code_dir(game_id_built())));
    const auto library = jp::library_path(tccdir);
    if (!load_tcc(library)) { fprintf(stderr, "[jit] TinyCC library not found or incompatible: %s\n", library.u8string().c_str()); return false; }
    const auto incpath = jp::env_path("TF_JIT_INC", root / "include");
    const auto incdir = jp::tcc_path(incpath);
    const auto man = jp::read_all(gen / "modulos.tsv");
    if (man.empty()) { fprintf(stderr, "[jit] missing or empty modulos.tsv\n"); return false; }
    /* Compiled-code cache (2026-10-20): compiling the ~35 MB of translated C took ~2.3 s at every start. Each module is now compiled once to an
     * object file, gen/jitcache/<module>_<key>.o, and the following starts only load and link it. The key hashes the module source, the runtime
     * header the code includes (include/psp_rt.h), the host TinyCC library size and the compile flags: a new translation, a new runtime or other flags
     * compile again. Any cache failure (path TinyCC cannot open, disk full) falls back to compiling in memory. TF_JIT_NOCACHE=1 skips the cache. */
    const bool trace = !getenv("TF_JIT_NOTRACE"), ftrace = getenv("TF_JIT_FTRACE") != nullptr;   /* no TRC function trace / TF_FTRACE bisection hooks */
    const auto cache = jp::cache_path(gen);
    const bool use_cache = !getenv("TF_JIT_NOCACHE") && jp::prepare_cache(cache);
    uint64_t seed = (trace ? 1 : 0) | (ftrace ? 2 : 0);
    { const auto h = jp::read_all(incpath / "psp_rt.h"); seed = xxh64(h.data(), h.size(), seed);
      std::error_code ec; const auto size = fs::file_size(library, ec);
      if (!ec) seed ^= static_cast<uint64_t>(size) * 0x9E3779B97F4A7C15ull; }
    const auto t0 = std::chrono::steady_clock::now(); size_t pos = 0; int ok = 0, hits = 0;
    while (pos < man.size()) {
        size_t en = man.find('\n', pos); if (en == std::string::npos) en = man.size();
        std::string line = man.substr(pos, en - pos); pos = en + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t tab = line.find('\t'); if (tab == std::string::npos || line[0] == '#') continue;
        std::string c = line.substr(0, tab), iso = line.substr(tab + 1);
        const std::string src = jp::read_all(gen / fs::u8path(c + ".c")); if (src.empty()) { fprintf(stderr, "[jit] sem %s.c\n", c.c_str()); return false; }
        auto setup = [&](int otype) {
            TCCState *s = T.nw();
            configure_tcc(s, tccdir, incdir, otype);
            if (trace) T.def(s, "PSP_TRACE", "1");
            if (ftrace) T.def(s, "TF_FTRACE", "1");   /* bisection tool only (TF_FTRACE_FILE): it makes every function entry and every guest store a call */
            return s;
        };
        TCCState *s = nullptr;
        if (use_cache) {
            char key[17]; snprintf(key, sizeof key, "%016llx", (unsigned long long)xxh64(src.data(), src.size(), seed));
            const auto obj = cache / fs::u8path(c + "_" + key + ".o");
            if (!jp::file_exists(obj)) {   /* miss: compile to a temporary object, then move it in place (parallel replays) */
                const auto tmp = jp::temporary_object(obj);
                TCCState *o = setup(4);   /* 4 = TCC_OUTPUT_OBJ */
                const bool built = T.cstr(o, src.c_str()) >= 0 && T.outfile(o, jp::tcc_path(tmp).c_str()) >= 0;
                T.del(o);
                if (!built) { jp::remove_file(tmp); fprintf(stderr, "[jit] %s: cache nao gravado, compilando em memoria\n", c.c_str()); }
                else if (jp::publish_object(tmp, obj)) jp::drop_stale(cache, c, obj);
                else jp::remove_file(tmp);
            } else hits++;
            if (jp::file_exists(obj)) {
                s = setup(1); add_symbols(s);
                if (T.addfile(s, jp::tcc_path(obj).c_str()) < 0 || T.reloc(s, (void *)1) < 0) { fprintf(stderr, "[jit] %s: cache invalido, compilando em memoria\n", c.c_str()); T.del(s); jp::remove_file(obj); s = nullptr; }
            }
        }
        if (!s) {
            s = setup(1); add_symbols(s);   /* 1 = TCC_OUTPUT_MEMORY */
            if (T.cstr(s, src.c_str()) < 0) { fprintf(stderr, "[jit] erro compilando %s\n", c.c_str()); return false; }
            if (T.reloc(s, (void *)1) < 0) { fprintf(stderr, "[jit] erro ligando %s\n", c.c_str()); return false; }   /* TCC_RELOCATE_AUTO */
        }
        auto sym = [&](const char *suf) { return T.getsym(s, (c + "_" + suf).c_str()); };
        for (const char *need : {"base", "gp", "memsz", "textsz", "datasz", "bsssz", "entry", "fns", "nfns", "imports", "nimports", "exports", "nexports"})
            if (!sym(need)) { fprintf(stderr, "[jit] %s: o codigo gerado nao tem o simbolo %s_%s\n", c.c_str(), c.c_str(), need); return false; }   /* sem isto o ponteiro nulo era lido logo abaixo */
        g_names.push_back(c); g_names.push_back(iso);
        GenModule m = {};
        m.name = g_names[g_names.size() - 2].c_str(); m.iso_path = g_names.back().c_str();
        m.base = *(uint32_t *)sym("base"); m.gp = *(uint32_t *)sym("gp"); m.memsz = *(uint32_t *)sym("memsz"); m.textsz = *(uint32_t *)sym("textsz");
        m.datasz = *(uint32_t *)sym("datasz"); m.bsssz = *(uint32_t *)sym("bsssz"); m.entry = *(uint32_t *)sym("entry");
        m.fns = (const FnEntry *)sym("fns"); m.nfns = *(unsigned *)sym("nfns"); m.imps = (const ImportEntry *)sym("imports"); m.nimps = *(unsigned *)sym("nimports");
        m.exps = (const ExportEntry *)sym("exports"); m.nexps = *(unsigned *)sym("nexports");
        g_jit.push_back(m); ok++;   /* o TCCState fica vivo: o codigo gerado mora na memoria dele */
    }
    fprintf(stderr, "[jit] %d modulos compilados em memoria com o TinyCC em %.1f s (%d do cache)\n", ok, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), hits);
    if (getenv("TF_JIT_SELFTEST")) jit_selftest();
    g_jit_on = ok > 0; return g_jit_on;
}
/* TF_JIT_SELFTEST=1: compila um trecho com o TinyCC (mesmos simbolos do JIT) e imprime conversoes float -> int */
static void jit_selftest(void) {
    static const char *src = "#include \"psp_rt.h\"\nint selftest(float *v, int n, int *out) { for (int i = 0; i < n; i++) for (int m = 0; m < 4; m++) out[i * 4 + m] = f2i_(v[i], m); return 0; }\n";
    TCCState *s = T.nw();
    const auto root = jp::host_path(exe_dir());
    const auto incdir = jp::tcc_path(jp::env_path("TF_JIT_INC", root / "include"));
    const auto tccdir = jp::env_path("TF_JIT_TCC", root / "tcc");
    configure_tcc(s, tccdir, incdir, 1);
    T.addsym(s, "__builtin_clz", (const void *)jit_clz); T.addsym(s, "__builtin_bswap32", (const void *)jit_bswap32); T.addsym(s, "isunordered", (const void *)jit_isunordered);
    T.addsym(s, "tf_nearbyint", (const void *)jit_nearbyint); T.addsym(s, "tf_sqrtf", (const void *)jit_sqrtf); T.addsym(s, "tf_floor", (const void *)jit_floor); T.addsym(s, "tf_ceil", (const void *)jit_ceil); T.addsym(s, "tf_trunc", (const void *)jit_trunc);
    if (T.cstr(s, src) < 0 || T.reloc(s, (void *)1) < 0) { fprintf(stderr, "[jit] selftest nao compilou\n"); return; }
    int (*fn)(float *, int, int *) = (int (*)(float *, int, int *))T.getsym(s, "selftest");
    float v[] = {0.5f, 1.5f, 210.0f, -3.2f, 12.75f, 100000.f}; int out[24] = {};
    fn(v, 6, out);
    int bad = 0; for (int rep = 0; rep < 200000; rep++) { float w[2] = {210.0f, 355.0f + (rep & 7)}; int o[8]; fn(w, 2, o); if (o[1] != 210 || o[5] != 355 + (rep & 7)) { if (bad++ < 3) fprintf(stderr, "[jit] selftest REPETICAO %d: trunc(210)=%d trunc(%g)=%d\n", rep, o[1], w[1], o[5]); } }
    fprintf(stderr, "[jit] selftest: %d falhas em 200000 repeticoes\n", bad);
    for (int i = 0; i < 6; i++) fprintf(stderr, "[jit] selftest %g: nearest=%d trunc=%d ceil=%d floor=%d\n", v[i], out[i * 4], out[i * 4 + 1], out[i * 4 + 2], out[i * 4 + 3]);
}
const GenModule *gen_modules(unsigned *n) { *n = g_jit_on ? (unsigned)g_jit.size() : 0; return g_jit.data(); }
