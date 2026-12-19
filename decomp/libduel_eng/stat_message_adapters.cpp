/* EU stat output and command adapters; preserve native stack layouts. */
#include "effect_context.h"

namespace {
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kCalculateStatOutput = 0xEAF98, kStatFrameSize = 64;
constexpr uint32_t kStatOutputOffset = 20, kBaseAttackOffset = 48, kBaseDefenseOffset = 52;
constexpr uint32_t kFieldType = 0xEEE98, kFieldKind = 0xEF344, kAttributeMask = 0xEF7B4;
constexpr uint32_t kSubmitCommand = 0xEFA80, kMessageState = 0x111C80;
constexpr uint32_t kOwnerOperation = 0x2DC78, kDirectAttackGate = 0xE68E4, kOtherSideGate = 0xE6BF4;
/* The calculator writes into guest stack storage; do not zero uninitialized
 * scratch or substitute the calculated (rather than base) stat offsets. */
template<uint32_t Offset> void readBaseStat(SwapCtx &x) {
    GuestStack frame(x, kStatFrameSize);
    duel_eng::contextCall(x, kCalculateStatOutput, x.arg(0), x.arg(1), frame.addr()+kStatOutputOffset, x.arg(3));
    x.ret(x.at<uint32_t>(frame.addr()+Offset));
}
SwapReg reg_BaseAttack({"libduel_eng.ReadBaseAttack", MODULE, 0xEEA24, readBaseStat<kBaseAttackOffset>});
SwapReg reg_BaseDefense({"libduel_eng.ReadBaseDefense", MODULE, 0xEEA64, readBaseStat<kBaseDefenseOffset>});
void swap_FieldType(SwapCtx &x) { x.ret(duel_eng::contextCall(x, kFieldType, x.arg(0), x.arg(1), 0xFFFFFFFFu, x.arg(3))); }
SwapReg reg_FieldType({"libduel_eng.ReadFieldType", MODULE, 0xEEE90, swap_FieldType});
void swap_FieldKind(SwapCtx &x) { x.ret(duel_eng::contextCall(x, kFieldKind, x.arg(0), x.arg(1), 0, x.arg(3))); }
SwapReg reg_FieldKind({"libduel_eng.ReadFieldKind", MODULE, 0xEF7AC, swap_FieldKind});
void swap_CheckFieldAttribute(SwapCtx &x) {
    const uint32_t mask = 1u << (x.arg(2)&31u);
    GuestStack frame(x, 16);
    const uint32_t value = duel_eng::contextCall(x, kAttributeMask, x.arg(0), x.arg(1), x.arg(2), x.arg(3));
    x.ret(static_cast<int32_t>(value & mask) > 0);
}
SwapReg reg_CheckFieldAttribute({"libduel_eng.CheckFieldAttributeBit", MODULE, 0xEF8A8, swap_CheckFieldAttribute});
struct CommandWords { uint16_t command, first, second, third; };
static_assert(sizeof(CommandWords)==8, "native command scratch layout");
void swap_SendThreeHalfwords(SwapCtx &x) {
    const uint32_t command = x.arg(0);
    GuestStack frame(x, 32);
    const uint32_t scratch = frame.addr()+24;
    x.at<CommandWords>(scratch) = {uint16_t(command), uint16_t(x.arg(1)), uint16_t(x.arg(2)), uint16_t(x.arg(3))};
    x.ret(duel_eng::contextCall(x, kSubmitCommand, command, 0xFFFFFFFFu, scratch+2, 6));
}
SwapReg reg_SendThreeHalfwords({"libduel_eng.SendThreeHalfwordCommand", MODULE, 0xEF8DC, swap_SendThreeHalfwords});
void swap_ReadMessageState(SwapCtx &x) { x.ret(x.at<uint32_t>(x.addr(kMessageState))); }
SwapReg reg_ReadMessageState({"libduel_eng.ReadMessageState", MODULE, 0xF0468, swap_ReadMessageState});
/* Owner is the low bit of context byte +2; callback result is ignored. */
void swap_ForwardContextOwnerOperation(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = x.at<uint8_t>(x.arg(0)+2);
    x.ret(source);
    duel_eng::contextCall(x, kOwnerOperation, source&1u, 1, 0, 0);
    x.ret(0);
}
SwapReg reg_ForwardContextOwnerOperation({"libduel_eng.ForwardContextOwnerOperation", MODULE, 0xF05E4, swap_ForwardContextOwnerOperation});
void swap_SetEffectArgumentBit5(SwapCtx &x) {
    auto &flags = x.at<uint8_t>(x.arg(1) + 4);
    flags |= 1u << 5;
    x.ret(0);
}
SwapReg reg_SetEffectArgumentBit5({"libduel_eng.SetEffectArgumentBit5", MODULE, 0xF0AF8, swap_SetEffectArgumentBit5});
void swap_CheckDirectAttackGate(SwapCtx &x) {
    const uint32_t player = x.arg(0);
    GuestStack frame(x, 16);
    if (!duel_eng::contextCall(x, kDirectAttackGate, player, x.arg(1), x.arg(2), x.arg(3))) { x.ret(0); return; }
    x.ret(1);
    x.ret(duel_eng::contextCall(x, kOtherSideGate, 1u-player, x.arg(1), x.arg(2), x.arg(3)) == 0);
}
SwapReg reg_CheckDirectAttackGate({"libduel_eng.CheckDirectAttackGate", MODULE, 0xE6CE0, swap_CheckDirectAttackGate});
} // namespace
