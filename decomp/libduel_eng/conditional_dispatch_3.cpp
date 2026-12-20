/* EU callback dispatch group 3. See the accompanying contract and test. */
#include "conditional_dispatch_common.h"
namespace {
using namespace duel_eng::conditional_dispatch;
using duel_eng::contextCall;
constexpr const char *MODULE = "libduel_eng";

void dispatchByEventFive(SwapCtx &x) {
    GuestStack frame(x, 16);
    const bool five = event(x)==5;
    x.ret(5);x.ret(call(x, five?native::DispatchEventFive:native::DispatchOtherEvent));
}

void opponentRecordResult(SwapCtx &x) {
    const auto opponent = 1u-(source(x)&1u);
    x.ret(x.at<uint32_t>(x.addr(kPlayerRecordWord+opponent*kRecordStride))?2:1);
}

void queryOwnerCardDuringPhaseThree(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (phase(x)!=3){
        x.ret(0);
        return;
    }
    const auto s = source(x), card = uint32_t(contextBytes(x, x.arg(0)).cardId);
    x.ret(s);
    x.ret(contextCall(x, native::QueryOwnerCard, s&1u, 11, card, x.arg(3))!=0);
}

void queryThenInspectSourceHighByte(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0);
    if (call(x, native::QuerySourceContext)){
        x.ret(2);
        return;
    }
    x.ret(((contextBytes(x, context).sourceHigh>>4)&3u)==0);
}

void isEvent31Or32WithoutSecondArgument(SwapCtx &x) {
    if (x.arg(1)) {
        x.ret(0);
        return;
    }
    const auto e = event(x);
    x.ret(e==31||e==32);
}

template<uint32_t PacketKind, uint32_t Argument>
void enqueueOwnerTaggedPacket(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t packet = PacketKind|((source(x)&1u)<<15);
    x.ret(packet);
    contextCall(x, native::EnqueueActionPacket, packet, Argument, 0, 0);
    x.ret(0);
}

void requestContextWhenFixedCardQueryNonpositive(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0);
    if (static_cast<int32_t>(contextCall(x, native::QueryFixedCard, 0x12FB, x.arg(1), x.arg(2), x.arg(3)))<=0)
        contextCall(x, native::RequestContext, context, x.arg(1), x.arg(2), x.arg(3));
    x.ret(0);
}

SwapReg r725f8({"libduel_eng.DispatchByEventFive", MODULE, 0x725F8,
    dispatchByEventFive});
SwapReg r73628({"libduel_eng.OpponentRecordResult", MODULE, 0x73628,
    opponentRecordResult});
SwapReg r766dc({"libduel_eng.QueryOwnerCardDuringPhaseThree", MODULE, 0x766DC,
    queryOwnerCardDuringPhaseThree});
SwapReg r7719c({"libduel_eng.QueryThenInspectSourceHighByte", MODULE, 0x7719C,
    queryThenInspectSourceHighByte});
SwapReg r773b8({"libduel_eng.IsEvent31Or32WithoutSecondArgument", MODULE, 0x773B8,
    isEvent31Or32WithoutSecondArgument});
SwapReg r7aef0({"libduel_eng.EnqueueOwnerTaggedPacket39", MODULE, 0x7AEF0,
    enqueueOwnerTaggedPacket<0x27, 0>});
SwapReg r804f8({"libduel_eng.RequestContextWhenFixedCardQueryNonpositive", MODULE, 0x804F8,
    requestContextWhenFixedCardQueryNonpositive});
SwapReg r813cc({"libduel_eng.EnqueueOwnerTaggedPacket28", MODULE, 0x813CC,
    enqueueOwnerTaggedPacket<0x1C, 1>});
} // namespace
