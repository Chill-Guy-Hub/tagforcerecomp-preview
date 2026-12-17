#include "coro.h"
#include <cfenv>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#if defined(__linux__)
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

struct Fixture {
    Coro co{};
    void* scheduler = nullptr;
    int event = 0;
    bool valid = true;
};

static void entry(void* context) {
    auto& f = *static_cast<Fixture*>(context);
    volatile int local = 17;
    if (std::fesetround(FE_DOWNWARD)) f.valid = false;
    f.event = local;
    tf_coro_switch(&f.co.sp, f.scheduler);
    if (std::fegetround() != FE_DOWNWARD) f.valid = false;
    ++local;
    f.event = local;
    tf_coro_switch(&f.co.sp, f.scheduler);
    // This function never returns; the test leaves it suspended.
    std::abort();
}

static bool check(bool ok, const char* message) {
    if (!ok) std::fprintf(stderr, "FAIL: %s\n", message);
    return ok;
}

int main() {
    Fixture f;
    if (!check(!coro_recommit(f.co), "recommit without reservation fails")) return 1;
    if (!check(coro_create(f.co, entry, &f), "create coroutine")) return 1;
    auto* const base = f.co.base;
    if (!check(std::fesetround(FE_UPWARD) == 0, "set scheduler FP mode")) return 1;
    tf_coro_switch(&f.scheduler, f.co.sp);
    if (!check(f.event == 17 && f.valid, "first yield") ||
        !check(std::fegetround() == FE_UPWARD, "scheduler FP control preserved")) return 1;

    // Save only the suspended stack and its pointer, then exercise the public
    // release/recommit contract and resume the saved context at that address.
    auto* const saved = static_cast<uint8_t*>(f.co.sp);
    const std::vector<uint8_t> snapshot(saved, f.co.top());
    tf_coro_switch(&f.scheduler, f.co.sp);
    if (!check(f.event == 18 && f.valid, "second yield with live local")) return 1;
    coro_release(f.co);
    if (!check(!f.co.committed && f.co.base == base, "release retains address")) return 1;
    if (!check(coro_recommit(f.co), "recommit") ||
        !check(f.co.base == base && f.co.committed, "recommit retains address")) return 1;
    bool zeroed = true;
    for (size_t i = 0; i < snapshot.size(); ++i)
        if (saved[i] != 0) { zeroed = false; break; }
    if (!check(zeroed, "released stack pages are zero-filled")) return 1;

    std::memcpy(saved, snapshot.data(), snapshot.size());
    f.co.sp = saved;
    f.event = 0;
    tf_coro_switch(&f.scheduler, f.co.sp);
    if (!check(f.event == 18 && f.valid, "saved context resumes at original address") ||
        !check(std::fegetround() == FE_UPWARD, "scheduler FP control restored")) return 1;

#if defined(__linux__)
    // Check the guard in a child so a successful protection fault does not
    // terminate the test process. No game code or assets are involved.
    const rlimit no_core{0, 0};
    if (!check(setrlimit(RLIMIT_CORE, &no_core) == 0, "disable child core dumps")) return 1;
    const pid_t child = fork();
    if (child == 0) {
        *static_cast<volatile uint8_t*>(f.co.base) = 1;
        _exit(0);
    }
    int status = 0;
    if (!check(child > 0 && waitpid(child, &status, 0) == child &&
        WIFSIGNALED(status) && WTERMSIG(status) == SIGSEGV, "guard rejects writes")) return 1;
#endif
    coro_release(f.co);
    if (!check(coro_create(f.co, entry, &f), "recreate in reservation") ||
        !check(f.co.base == base, "recreate retains address")) return 1;
    tf_coro_switch(&f.scheduler, f.co.sp);
    if (!check(f.event == 17, "recreated context starts at entry")) return 1;
    coro_release(f.co);
    std::puts("Host coroutine checks passed");
    return 0;
}
