/* EU thin wrappers that tail-call the shared command publisher with command 49
 * and a selector. See docs/tf1effects/HOST_COMMAND49_WRAPPERS.md. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
namespace fn {
constexpr uint32_t PublishCommand = offsetOf(0x09F62D88);
}
constexpr uint32_t kCommand49 = 49;
constexpr uint32_t kLow16 = 0xFFFF;
constexpr uint32_t kSelectorNineFlags = 0xFF0000;
constexpr uint32_t kSelectorFourConstant = 231;

/** Original wrappers jump to the publisher, so its result and registers are the
 * wrapper's own. r4..r7 carry (command, selector, word0, word1); r8..r11 and
 * everything else are left as received. */
void tailPublish(SwapCtx &x, uint32_t selector, uint32_t word0, uint32_t word1) {
    x.ret(contextCall(x, fn::PublishCommand, kCommand49, selector, word0, word1));
}

/** Selector 1: word0 = argument 0, word1 = 0. */
void publishSelector1(SwapCtx &x) { tailPublish(x, 1, x.arg(0), 0); }
/** Selector 2: forwards arguments 0 and 1 unchanged. */
void publishSelector2(SwapCtx &x) { tailPublish(x, 2, x.arg(0), x.arg(1)); }
/** Selector 4: word0 is the constant 231, word1 = argument 0. */
void publishSelector4(SwapCtx &x) { tailPublish(x, 4, kSelectorFourConstant, x.arg(0)); }
/** Selector 5: forwards arguments 0 and 1 unchanged. */
void publishSelector5(SwapCtx &x) { tailPublish(x, 5, x.arg(0), x.arg(1)); }
/** Selector 6: word1 packs argument 1 (low half) and argument 2 (high half). */
void publishSelector6(SwapCtx &x) {
    const uint32_t high = (x.arg(2) & kLow16) << 16, low = x.arg(1) & kLow16;
    x.c->r[2] = high;
    x.c->r[3] = low;
    tailPublish(x, 6, x.arg(0), low | high);
}
/** Selector 8: word0 = argument 0, word1 = 0. */
void publishSelector8(SwapCtx &x) { tailPublish(x, 8, x.arg(0), 0); }
/** Selector 9 with the 0xFF0000 flag bits and argument 1 as the low half. */
void publishSelector9Flagged(SwapCtx &x) {
    const uint32_t low = x.arg(1) & kLow16;
    x.c->r[2] = kSelectorNineFlags;
    x.c->r[3] = low;
    tailPublish(x, 9, x.arg(0), low | kSelectorNineFlags);
}
/** Selector 9 with argument 1 as the low half and argument 2 as the high half. */
void publishSelector9Packed(SwapCtx &x) {
    const uint32_t high = (x.arg(2) & kLow16) << 16, low = x.arg(1) & kLow16;
    x.c->r[2] = high;
    x.c->r[3] = low;
    tailPublish(x, 9, x.arg(0), low | high);
}
/** Selector 11: no payload words; arguments are not read. */
void publishSelector11(SwapCtx &x) { tailPublish(x, 11, 0, 0); }
/** Selector 12: word0 = argument 0, word1 = 0. */
void publishSelector12(SwapCtx &x) { tailPublish(x, 12, x.arg(0), 0); }

/** Selector 10: word0 = argument 0; word1 packs argument 1 (low half) and a
 * 16-bit value built from argument 2's low nibble (with bit 4 set) and
 * argument 3's low byte in bits 8..15. r2 keeps argument 1's low half and r3
 * the packed value shifted into the high half. */
void publishSelector10(SwapCtx &x) {
    const uint32_t packed = ((x.arg(2) & 0xF) | 0x10) | ((x.arg(3) & 0xFF) << 8);
    const uint32_t low = x.arg(1) & kLow16, high = packed << 16;
    x.c->r[2] = low;
    x.c->r[3] = high;
    tailPublish(x, 10, x.arg(0), low | high);
}
/** Selector 13: forwards arguments 0 and 1 unchanged. */
void publishSelector13(SwapCtx &x) { tailPublish(x, 13, x.arg(0), x.arg(1)); }

// clang-format off
SwapReg rS1({"libduel_eng.PublishCommand49Selector1","libduel_eng",offsetOf(0x09EB1138),publishSelector1});
SwapReg rS2({"libduel_eng.PublishCommand49Selector2","libduel_eng",offsetOf(0x09EB114C),publishSelector2});
SwapReg rS4({"libduel_eng.PublishCommand49Selector4","libduel_eng",offsetOf(0x09EB1290),publishSelector4});
SwapReg rS5({"libduel_eng.PublishCommand49Selector5","libduel_eng",offsetOf(0x09EB12A4),publishSelector5});
SwapReg rS6({"libduel_eng.PublishCommand49Selector6","libduel_eng",offsetOf(0x09EB12B8),publishSelector6});
SwapReg rS8({"libduel_eng.PublishCommand49Selector8","libduel_eng",offsetOf(0x09EB12F8),publishSelector8});
SwapReg rS9F({"libduel_eng.PublishCommand49Selector9Flagged","libduel_eng",offsetOf(0x09EB130C),publishSelector9Flagged});
SwapReg rS9P({"libduel_eng.PublishCommand49Selector9Packed","libduel_eng",offsetOf(0x09EB1328),publishSelector9Packed});
SwapReg rS11({"libduel_eng.PublishCommand49Selector11","libduel_eng",offsetOf(0x09EB13C0),publishSelector11});
SwapReg rS12({"libduel_eng.PublishCommand49Selector12","libduel_eng",offsetOf(0x09EB13D4),publishSelector12});
SwapReg rS10({"libduel_eng.PublishCommand49Selector10","libduel_eng",offsetOf(0x09EB1348),publishSelector10});
SwapReg rS13({"libduel_eng.PublishCommand49Selector13","libduel_eng",offsetOf(0x09EB13E8),publishSelector13});
// clang-format on
} // namespace
