/* EU thin wrappers that tail-call the request recorder with a selector and up
 * to two packed halfwords. See docs/tf1effects/REQUEST_SELECTOR_WRAPPERS.md. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
namespace fn {
// Stores (word0, selector, halfword0, halfword1) in a global request record and
// jumps to the next native step. Its purpose beyond that is not established.
constexpr uint32_t RecordRequest = offsetOf(0x09E99404);
} // namespace fn
constexpr uint32_t kLow16 = 0xFFFF;

/** Original wrappers jump to the recorder, so its result and registers are the
 * wrapper's own. Argument 0 and r8..r11 are forwarded unchanged. */
void tailRecord(SwapCtx &x, uint32_t selector, uint32_t half0, uint32_t half1) {
    x.ret(contextCall(x, fn::RecordRequest, x.arg(0), selector, half0, half1));
}
/** (0, low16(arg1)); no scratch register is written. */
void recordHighZero(SwapCtx &x, uint32_t selector) {
    tailRecord(x, selector, 0, x.arg(1) & kLow16);
}
/** (low16(arg1), 0); no scratch register is written. */
void recordLowZero(SwapCtx &x, uint32_t selector) {
    tailRecord(x, selector, x.arg(1) & kLow16, 0);
}
/** (low16(arg1), low16(arg2)); r2 keeps low16(arg1) as in the originals. */
void recordTwoHalves(SwapCtx &x, uint32_t selector) {
    const uint32_t first = x.arg(1) & kLow16;
    x.c->r[2] = first;
    tailRecord(x, selector, first, x.arg(2) & kLow16);
}

void requestSelector4(SwapCtx &x) { recordHighZero(x, 4); }
void requestSelector5(SwapCtx &x) { recordTwoHalves(x, 5); }
void requestSelector6Single(SwapCtx &x) { recordLowZero(x, 6); }
void requestSelector6Pair(SwapCtx &x) { recordTwoHalves(x, 6); }
/** Selector 8 forwards argument 1 whole and packs two bytes: arg2 low byte in
 * bits 8..15 and arg3 low byte in bits 0..7. r3 keeps the low arg3 byte. */
void requestSelector8(SwapCtx &x) {
    const uint32_t lowByte = x.arg(3) & 0xFF;
    const uint32_t packed = lowByte | ((x.arg(2) & 0xFF) << 8);
    x.c->r[2] = packed;
    x.c->r[3] = lowByte;
    tailRecord(x, 8, x.arg(1), packed & kLow16);
}
void requestSelector9(SwapCtx &x) { recordTwoHalves(x, 9); }
void requestSelector14(SwapCtx &x) { recordTwoHalves(x, 14); }
void requestSelector15Single(SwapCtx &x) { recordLowZero(x, 15); }
void requestSelector15Pair(SwapCtx &x) { recordTwoHalves(x, 15); }

// clang-format off
SwapReg r4({"libduel_eng.RequestSelector4","libduel_eng",offsetOf(0x09E996C4),requestSelector4});
SwapReg r5({"libduel_eng.RequestSelector5","libduel_eng",offsetOf(0x09E996D4),requestSelector5});
SwapReg r6s({"libduel_eng.RequestSelector6Single","libduel_eng",offsetOf(0x09E996E8),requestSelector6Single});
SwapReg r6p({"libduel_eng.RequestSelector6Pair","libduel_eng",offsetOf(0x09E996F8),requestSelector6Pair});
SwapReg r8({"libduel_eng.RequestSelector8","libduel_eng",offsetOf(0x09E9971C),requestSelector8});
SwapReg r9({"libduel_eng.RequestSelector9","libduel_eng",offsetOf(0x09E9973C),requestSelector9});
SwapReg r14({"libduel_eng.RequestSelector14","libduel_eng",offsetOf(0x09E99810),requestSelector14});
SwapReg r15s({"libduel_eng.RequestSelector15Single","libduel_eng",offsetOf(0x09E997A4),requestSelector15Single});
SwapReg r15p({"libduel_eng.RequestSelector15Pair","libduel_eng",offsetOf(0x09E997B4),requestSelector15Pair});
SwapReg r16({"libduel_eng.RequestSelector16","libduel_eng",offsetOf(0x09E997C8),[](SwapCtx &x) { recordTwoHalves(x, 16); }});
// clang-format on
} // namespace
