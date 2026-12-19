/* EU one-to-five-instruction tail forwarders: each fixes or moves a few
 * argument registers and jumps to a shared native step.
 * See docs/tf1effects/TAIL_FORWARDERS.md. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
namespace fn {
constexpr uint32_t ForwardA = offsetOf(0x09F5A224);
constexpr uint32_t QueryStepWithConstant = offsetOf(0x09EAA640);
constexpr uint32_t ZeroSelectorStep = offsetOf(0x09EAD110);
constexpr uint32_t AllBitsSelectorStep = offsetOf(0x09EB49D0);
constexpr uint32_t DualArgumentStepA = offsetOf(0x09F2B0E0);
constexpr uint32_t DualArgumentStepB = offsetOf(0x09F2CCB4);
constexpr uint32_t ModeFourteenStep = offsetOf(0x09F2E9CC);
constexpr uint32_t GlobalAddressStep = offsetOf(0x09F4BAE0);
constexpr uint32_t ForwardB = offsetOf(0x09E73DAC);
constexpr uint32_t ForwardC = offsetOf(0x09E715EC);
} // namespace fn

constexpr uint32_t kSelectorValue = 5119, kZero = 0, kAllBits = 0xFFFFFFFFu;
constexpr uint32_t kDualMode = 11, kModeFourteen = 14;
constexpr uint32_t kUnmappedGlobal = 0x09F7DA84; // address passed as argument 1; purpose not mapped

/** Tail call with all eight argument registers, so r4..r11 are the callee's. */
void tail(SwapCtx &x, uint32_t callee, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4,
          uint32_t a5, uint32_t a6, uint32_t a7) {
    x.ret(x.callLocal(callee, a0, a1, a2, a3, a4, a5, a6, a7));
}
/** Unchanged forward of all argument registers. */
void forward(SwapCtx &x, uint32_t callee) {
    tail(x, callee, x.arg(0), x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
/** Jump with argument 1 replaced by a constant. */
void withArgument1(SwapCtx &x, uint32_t callee, uint32_t value) {
    tail(x, callee, x.arg(0), value, x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
/** Jump that inserts the constant 11 as argument 1 and shifts arguments 1..3
 * up by one register; r2 keeps the old argument 2. */
void insertDualMode(SwapCtx &x, uint32_t callee) {
    x.c->r[2] = x.arg(2);
    tail(x, callee, x.arg(0), kDualMode, x.arg(1), x.arg(2), x.arg(3), x.arg(5), x.arg(6), x.arg(7));
}

void forwardA(SwapCtx &x) { forward(x, fn::ForwardA); }
void queryStepWithConstant(SwapCtx &x) { withArgument1(x, fn::QueryStepWithConstant, kSelectorValue); }
void zeroSelectorStep(SwapCtx &x) { withArgument1(x, fn::ZeroSelectorStep, kZero); }
/** Argument 2 becomes all ones. */
void allBitsSelectorStep(SwapCtx &x) {
    tail(x, fn::AllBitsSelectorStep, x.arg(0), x.arg(1), kAllBits, x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
void dualArgumentStepA(SwapCtx &x) { insertDualMode(x, fn::DualArgumentStepA); }
void dualArgumentStepB(SwapCtx &x) { insertDualMode(x, fn::DualArgumentStepB); }
/** Arguments 3..5 become 14, 0, 0 (registers r7, r8, r9). */
void modeFourteenStep(SwapCtx &x) {
    tail(x, fn::ModeFourteenStep, x.arg(0), x.arg(1), x.arg(2), kModeFourteen, 0, 0, x.arg(6), x.arg(7));
}
/** Argument 1 becomes the address of an unmapped global of this module copy. */
void globalAddressStep(SwapCtx &x) { withArgument1(x, fn::GlobalAddressStep, x.moved(kUnmappedGlobal, kModuleBase)); }
void forwardB(SwapCtx &x) { forward(x, fn::ForwardB); }
void forwardC(SwapCtx &x) { forward(x, fn::ForwardC); }

// clang-format off
SwapReg rA({"libduel_eng.ForwardToStep5A224","libduel_eng",offsetOf(0x09E7E5C0),forwardA});
SwapReg rQ({"libduel_eng.QueryStepWithSelector5119","libduel_eng",offsetOf(0x09EAA77C),queryStepWithConstant});
SwapReg rZ({"libduel_eng.ZeroSelectorStep","libduel_eng",offsetOf(0x09EAE3CC),zeroSelectorStep});
SwapReg rAll({"libduel_eng.AllBitsSelectorStep","libduel_eng",offsetOf(0x09EB49C8),allBitsSelectorStep});
SwapReg rDualA({"libduel_eng.DualArgumentStepA","libduel_eng",offsetOf(0x09F2B990),dualArgumentStepA});
SwapReg rDualB({"libduel_eng.DualArgumentStepB","libduel_eng",offsetOf(0x09F2BCEC),dualArgumentStepB});
SwapReg rMode({"libduel_eng.ModeFourteenStep","libduel_eng",offsetOf(0x09F2F308),modeFourteenStep});
SwapReg rTable({"libduel_eng.GlobalAddressStep","libduel_eng",offsetOf(0x09F623E8),globalAddressStep});
SwapReg rB({"libduel_eng.ForwardToStep73DAC","libduel_eng",offsetOf(0x09F625E4),forwardB});
SwapReg rC({"libduel_eng.ForwardToStep715EC","libduel_eng",offsetOf(0x09F62BDC),forwardC});
// clang-format on
} // namespace
