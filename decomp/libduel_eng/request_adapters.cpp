/* EU request phase/wait adapters. Keep native request and host call boundaries. */
#include "effect_context.h"

namespace {
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kPhaseRequest = 0xD5A50, kRequestFlag = 0xF75D0;
constexpr uint32_t kWriteSetupKey = 0x48574, kHostCall = 0xF7588;
constexpr uint32_t kRequestState = 0x10D8CC, kWaitCounter = 0x10D8D0;
constexpr uint32_t kRequestParameter = 0x10D0C2;

/* Native tail adapters: replace a0 only, leaving the other arguments intact. */
template<uint32_t Phase> void requestPhase(SwapCtx &x) {
    x.ret(duel_eng::contextCall(x, kPhaseRequest, Phase, x.arg(1), x.arg(2), x.arg(3)));
}
SwapReg reg_Phase0({"libduel_eng.RequestPhase0", MODULE, 0xD5AEC, requestPhase<0>});
SwapReg reg_Phase1({"libduel_eng.RequestPhase1", MODULE, 0xD5AF4, requestPhase<1>});
SwapReg reg_Phase2({"libduel_eng.RequestPhase2", MODULE, 0xD5AFC, requestPhase<2>});
SwapReg reg_Phase3({"libduel_eng.RequestPhase3", MODULE, 0xD5B04, requestPhase<3>});
SwapReg reg_Phase4({"libduel_eng.RequestPhase4", MODULE, 0xD5B0C, requestPhase<4>});
SwapReg reg_Phase5({"libduel_eng.RequestPhase5", MODULE, 0xD5B14, requestPhase<5>});

/* Check flag 5; when clear, write key 10=0 before clearing request state. */
void swap_WaitForFlag5(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t pending = duel_eng::contextCall(x, kRequestFlag, 5, x.arg(1), x.arg(2), x.arg(3));
    if (pending != 0)
        return;
    duel_eng::contextCall(x, kWriteSetupKey, 10, 0, x.arg(2), x.arg(3));
    x.at<uint32_t>(x.addr(kRequestState)) = 0;
}
SwapReg reg_WaitForFlag5({"libduel_eng.WaitForRequestFlag5", MODULE, 0xD5B1C, swap_WaitForFlag5});

/* Compare the old unsigned counter to the halfword threshold, then increment
 * unconditionally with wrap. The return register is unchanged. */
void swap_AdvanceRequestWaitCounter(SwapCtx &x) {
    auto &counter = x.at<uint32_t>(x.addr(kWaitCounter));
    const uint32_t old = counter++;
    if (old >= x.at<uint16_t>(x.addr(kRequestParameter)))
        x.at<uint32_t>(x.addr(kRequestState)) = 0;
}
SwapReg reg_AdvanceRequestWaitCounter({"libduel_eng.AdvanceRequestWaitCounter", MODULE, 0xD5C98, swap_AdvanceRequestWaitCounter});

/* Native host operation 0x36 receives the request halfword, then clears state. */
void swap_ForwardHostRequest36(SwapCtx &x) {
    GuestStack frame(x, 16);
    // MIPS HI16 is rounded for the signed LO16, even at an unaligned base.
    x.ret((x.addr(kRequestParameter) + 0x8000u) & 0xFFFF0000u);
    duel_eng::contextCall(x, kHostCall, 0x36, x.at<uint16_t>(x.addr(kRequestParameter)), 0, 0);
    x.at<uint32_t>(x.addr(kRequestState)) = 0;
}
SwapReg reg_ForwardHostRequest36({"libduel_eng.ForwardHostRequest36", MODULE, 0xD6580, swap_ForwardHostRequest36});
void swap_ClearRequestState(SwapCtx &x) { x.at<uint32_t>(x.addr(kRequestState)) = 0; }
SwapReg reg_ClearRequestState({"libduel_eng.ClearRequestState", MODULE, 0xD65B4, swap_ClearRequestState});
} // namespace
