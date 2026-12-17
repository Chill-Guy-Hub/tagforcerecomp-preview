/* Host-only stackful coroutines for Linux x86-64 (System V ABI).
 * The saved context lives entirely on the reserved stack. This implementation
 * uses the local ABI; snapshots are not interchangeable with Windows.
 */
#if defined(__linux__) && defined(__x86_64__) && !defined(__EMSCRIPTEN__)
#include "coro.h"
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <sys/mman.h>
#include <unistd.h>

// Saved context: MXCSR (4), x87 control (2), padding (2), r15, r14,
// r13, r12, rbx, rbp, return address. The trampoline is entered with
// a 16-byte aligned stack, ready to call the coroutine's entry function.
asm(
    ".text\n"
    ".globl tf_coro_switch\n"
    ".type tf_coro_switch, @function\n"
    "tf_coro_switch:\n"
    "    pushq %rbp\n"
    "    pushq %rbx\n"
    "    pushq %r12\n"
    "    pushq %r13\n"
    "    pushq %r14\n"
    "    pushq %r15\n"
    "    subq $8, %rsp\n"
    "    stmxcsr 0(%rsp)\n"
    "    fnstcw 4(%rsp)\n"
    "    movq %rsp, (%rdi)\n"
    "    movq %rsi, %rsp\n"
    "    ldmxcsr 0(%rsp)\n"
    "    fldcw 4(%rsp)\n"
    "    addq $8, %rsp\n"
    "    popq %r15\n"
    "    popq %r14\n"
    "    popq %r13\n"
    "    popq %r12\n"
    "    popq %rbx\n"
    "    popq %rbp\n"
    "    retq\n"
    ".size tf_coro_switch, .-tf_coro_switch\n"
    ".globl tf_coro_tramp_linux\n"
    ".type tf_coro_tramp_linux, @function\n"
    "tf_coro_tramp_linux:\n"
    "    movq %r13, %rdi\n"
    "    callq *%r12\n"
    "    ud2\n"
    ".size tf_coro_tramp_linux, .-tf_coro_tramp_linux\n"
);
extern "C" void tf_coro_tramp_linux();

namespace {
struct StackFrame {
    uint32_t mxcsr;
    uint16_t x87_control;
    uint16_t padding;
    uintptr_t r15, r14, r13, r12, rbx, rbp, pc;
};
static_assert(sizeof(StackFrame) == 64, "Unexpected host context size");
static_assert(offsetof(StackFrame, r12) == 32, "Unexpected saved register offset");
static_assert(offsetof(StackFrame, pc) == 56, "Unexpected return address offset");

size_t page_size() {
    const long n = sysconf(_SC_PAGESIZE);
    return n > 0 ? static_cast<size_t>(n) : 0;
}

size_t stack_size(size_t page) {
    constexpr size_t limit = std::numeric_limits<size_t>::max();
    unsigned long long kb = 4096;
    if (const char* value = getenv("TF_STACK_KB")) {
        char* end = nullptr;
        errno = 0;
        if (*value >= '0' && *value <= '9') {
            const unsigned long long n = strtoull(value, &end, 10);
            if (!errno && end && !*end) kb = n;
        }
    }
    if (kb < 256) kb = 256;
    if (!page || kb > (limit - (page - 1)) / 1024) return 0;
    const size_t bytes = static_cast<size_t>(kb) * 1024;
    return ((bytes + page - 1) / page) * page;
}
} // namespace

bool coro_recommit(Coro& c) {
    const size_t guard = page_size();
    if (!c.base || !guard || c.size <= guard) return false;
    if (c.committed) return true;
    if (mprotect(c.base + guard, c.size - guard, PROT_READ | PROT_WRITE) != 0)
        return false;
    c.committed = true;
    return true;
}

void coro_release(Coro& c) {
    if (!c.base || !c.committed) return;
    // Keep virtual addresses stable while discarding and protecting pages.
    // In a private anonymous Linux mapping, discarded pages read as zero after
    // recommit. The caller must only release a suspended/dormant coroutine.
    if (mprotect(c.base, c.size, PROT_NONE) != 0 ||
        madvise(c.base, c.size, MADV_DONTNEED) != 0) {
        perror("[coro] release");
        abort();
    }
    c.committed = false;
}

bool coro_create(Coro& c, CoroFn fn, void* arg) {
    if (!fn) return false;
    if (!c.base) {
        const size_t guard = page_size();
        const size_t size = stack_size(guard);
        if (!size || size <= guard) return false;
        void* mapping = mmap(nullptr, size, PROT_NONE,
                             MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (mapping == MAP_FAILED) return false;
        c.base = static_cast<uint8_t*>(mapping);
        c.size = size;
        c.committed = false;
        c.sp = nullptr;
        if (!coro_recommit(c)) {
            munmap(c.base, c.size);
            c = Coro{};
            return false;
        }
    } else if (!coro_recommit(c)) {
        return false;
    }
    auto* frame = reinterpret_cast<StackFrame*>(c.top() - sizeof(StackFrame));
    StackFrame initial{};
    initial.mxcsr = 0x1f80;
    initial.x87_control = 0x037f;
    initial.r12 = reinterpret_cast<uintptr_t>(fn);
    initial.r13 = reinterpret_cast<uintptr_t>(arg);
    initial.pc = reinterpret_cast<uintptr_t>(&tf_coro_tramp_linux);
    memcpy(frame, &initial, sizeof initial);
    c.sp = frame;
    return true;
}
#endif
