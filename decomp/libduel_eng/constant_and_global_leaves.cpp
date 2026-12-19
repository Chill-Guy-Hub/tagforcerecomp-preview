/* EU leaf functions: constant results and plain reads or clears of module globals.
 * See docs/tf1effects/CONSTANT_AND_GLOBAL_LEAVES.md. */
#include "../common/swap.h"
#include "duel_data.h"

namespace {
using namespace duel_eng;

// Module-relative globals; their purpose is not established.
constexpr uint32_t kUnknownBlock = 0x111CC0;   // see UnknownBlock
constexpr uint32_t kUnknownHalfword = 0x111D1E; // 16-bit global read by one leaf
constexpr uint32_t kUnknownWord = 0x10CF8C;     // 32-bit global read by one leaf

/** Three words of a global block; the bytes between are never touched here. */
struct UnknownBlock {
    uint32_t unknown00;
    uint32_t unknown04;
    uint8_t unknown08[8];
    uint32_t unknown10;
};
static_assert(offsetof(UnknownBlock, unknown04) == 0x04 && offsetof(UnknownBlock, unknown10) == 0x10);

/** The originals are two instructions: load a small constant into r2 and return. */
void alwaysFalse(SwapCtx &x) { x.ret(0); }
void alwaysTrue(SwapCtx &x) { x.ret(1); }

/** Returns the unsigned halfword global. */
void readUnknownHalfword(SwapCtx &x) { x.ret(x.at<uint16_t>(x.addr(kUnknownHalfword))); }
/** Returns the 32-bit global. */
void readUnknownWord(SwapCtx &x) { x.ret(x.at<uint32_t>(x.addr(kUnknownWord))); }
/** Clears unknown00 and unknown10. r3 keeps the upper half of the relocated
 * address used by the last store. */
void clearUnknownBlock(SwapCtx &x) {
    auto &block = x.at<UnknownBlock>(x.addr(kUnknownBlock));
    block.unknown00 = 0;
    block.unknown10 = 0;
    x.c->r[3] = (x.addr(kUnknownBlock + offsetof(UnknownBlock, unknown10)) + 0x8000u) & 0xFFFF0000u;
}
/** Returns unknown00 when unknown04 is nonzero, otherwise 0. */
void readUnknown00IfUnknown04(SwapCtx &x) {
    const auto &block = x.at<UnknownBlock>(x.addr(kUnknownBlock));
    x.ret(block.unknown04 ? block.unknown00 : 0);
}

// clang-format off
SwapReg rF1({"libduel_eng.AlwaysFalseStubA","libduel_eng",offsetOf(0x09E6B800),alwaysFalse});
SwapReg rF2({"libduel_eng.AlwaysFalseStubB","libduel_eng",offsetOf(0x09EECC10),alwaysFalse});
SwapReg rT1({"libduel_eng.AlwaysTrueStubA","libduel_eng",offsetOf(0x09E72798),alwaysTrue});
SwapReg rT2({"libduel_eng.AlwaysTrueStubB","libduel_eng",offsetOf(0x09E830AC),alwaysTrue});
SwapReg rT3({"libduel_eng.AlwaysTrueStubC","libduel_eng",offsetOf(0x09E9822C),alwaysTrue});
SwapReg rT4({"libduel_eng.AlwaysTrueStubD","libduel_eng",offsetOf(0x09EB18A0),alwaysTrue});
SwapReg rHalf({"libduel_eng.ReadUnknownHalfword111D1E","libduel_eng",offsetOf(0x09E99AB4),readUnknownHalfword});
SwapReg rWord({"libduel_eng.ReadUnknownWord10CF8C","libduel_eng",offsetOf(0x09F17920),readUnknownWord});
SwapReg rClear({"libduel_eng.ClearUnknownBlock111CC0","libduel_eng",offsetOf(0x09E9CDAC),clearUnknownBlock});
SwapReg rGate({"libduel_eng.ReadUnknown00IfUnknown04","libduel_eng",offsetOf(0x09E9C6A8),readUnknown00IfUnknown04});
// clang-format on
} // namespace
