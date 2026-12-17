#include "platform_memory.h"
#include <cstdio>
#include <cstring>
#include <limits>
#if defined(__linux__) || defined(__APPLE__)
#include <csignal>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

using tf::platform::MemoryAccess;
using tf::platform::VirtualMemory;

static bool check(bool ok, const char* message) {
    if (!ok) std::fprintf(stderr, "FAIL: %s\n", message);
    return ok;
}

#if defined(__linux__) || defined(__APPLE__)
static bool access_faults(volatile uint8_t* address, bool write) {
    const pid_t child = fork();
    if (child == 0) {
        const rlimit no_core{0, 0};
        if (setrlimit(RLIMIT_CORE, &no_core) != 0) _exit(2);
        if (write) *address = 9;
        else { volatile uint8_t value = *address; (void)value; }
        _exit(0);
    }
    int status = 0;
    return child > 0 && waitpid(child, &status, 0) == child &&
        WIFSIGNALED(status) && (WTERMSIG(status) == SIGSEGV || WTERMSIG(status) == SIGBUS);
}
#endif

int main() {
    const size_t page = VirtualMemory::page_size();
    VirtualMemory memory;
    if (!check(page > 0, "host page size") ||
        !check(!memory.reserve(0), "reject empty reservation") ||
        !check(!memory.reserve(page + 1), "reject unaligned reservation") ||
        !check(!memory.commit(0, page), "reject commit before reserve") ||
        !check(memory.reserve(8 * page), "reserve sparse region")) return 1;
    auto* const base = memory.data();
    if (!check(base && memory.size() == 8 * page, "reservation state") ||
        !check(!memory.reserve(page), "reject replacing live reservation") ||
        !check(!memory.commit(1, page), "reject unaligned offset") ||
        !check(!memory.commit(0, page + 1), "reject unaligned length") ||
        !check(!memory.commit(8 * page, page), "reject outside reservation") ||
        !check(!memory.commit(std::numeric_limits<size_t>::max(), page), "reject offset overflow") ||
        !check(!memory.commit(page, std::numeric_limits<size_t>::max()), "reject length overflow")) return 1;
#if defined(__linux__) || defined(__APPLE__)
    if (!check(access_faults(base, false), "uncommitted page inaccessible")) return 1;
#endif
    if (!check(memory.commit(page, 2 * page), "commit two adjacent pages")) return 1;
    for (size_t i = page; i < 3 * page; ++i)
        if (!check(base[i] == 0, "fresh page is zeroed")) return 1;
    std::memset(base + page, 0x37, page);
    std::memset(base + 2 * page, 0x62, page);
    if (!check(memory.protect(page, page, MemoryAccess::read_only), "read-only protection") ||
        !check(base[page] == 0x37, "read-only page retains data")) return 1;
#if defined(__linux__) || defined(__APPLE__)
    if (!check(access_faults(base + page, true), "read-only page rejects writes")) return 1;
#endif
    if (!check(memory.protect(page, page, MemoryAccess::none), "disable access")) return 1;
#if defined(__linux__) || defined(__APPLE__)
    if (!check(access_faults(base + page, false), "protected page rejects reads")) return 1;
#endif
    if (!check(memory.protect(page, page, MemoryAccess::read_write), "restore access") ||
        !check(base[page] == 0x37, "permissions preserve content") ||
        !check(memory.decommit(page, page), "decommit") ||
        !check(memory.data() == base, "decommit retains address")) return 1;
#if defined(__linux__) || defined(__APPLE__)
    if (!check(access_faults(base + page, false), "decommitted page inaccessible")) return 1;
#endif
    if (!check(memory.commit(page, page), "recommit")) return 1;
    for (size_t i = page; i < 2 * page; ++i)
        if (!check(base[i] == 0, "recommitted page is zeroed")) return 1;
    for (size_t i = 2 * page; i < 3 * page; ++i)
        if (!check(base[i] == 0x62, "adjacent committed page unchanged")) return 1;
    if (!check(!memory.decommit(7 * page, 2 * page), "reject invalid decommit") ||
        !check(!memory.protect(0, 0, MemoryAccess::none), "reject empty protect") ||
        !check(memory.release(), "release reservation") ||
        !check(!memory.data() && memory.size() == 0, "release resets state") ||
        !check(memory.release(), "release is idempotent")) return 1;
    std::puts("Host virtual memory checks passed");
    return 0;
}
