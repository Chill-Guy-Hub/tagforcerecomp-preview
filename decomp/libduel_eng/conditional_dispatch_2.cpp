/* EU callback dispatch group 2. See the accompanying contract and test. */
#include "conditional_dispatch_common.h"
namespace {
using namespace duel_eng::conditional_dispatch;
using duel_eng::contextCall;
constexpr const char *MODULE = "libduel_eng";

void isEventSixThroughEight(SwapCtx &x) {const auto e = event(x);x.ret(e>=6&&e<=8);}

void queryDuringPhaseTwoOrFour(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t p = phase(x);
    if (p!=2&&p!=4){
        x.ret(0);
        return;
    }
    x.ret(p);x.ret(call(x, native::QueryPhaseContext));
}

void acceptEvent35OrPositiveOwnerQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (event(x)==35){
        x.ret(1);
        return;
    }
    x.ret(static_cast<int32_t>(callOwner(x, native::QueryOwnerSigned, source(x), 1))>0);
}

void queryOwnerWhenFixedCardQueryIsZero(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    if (contextCall(x, native::QueryFixedCard, 0x135D, x.arg(1), x.arg(2), x.arg(3))){
        x.ret(0);
        return;
    }
    const uint32_t s = contextBytes(x, context).sourceLow;
    x.ret(callOwner(x, native::QueryOwner, s, x.arg(1))!=0);
}

void isEvent22WithOpposingPayloadOwner(SwapCtx &x) {
    if (event(x)!=22){
        x.ret(0);
        return;
    }
    const auto context = x.arg(0);
    const auto other = 1u-(source(x)&1u);
    x.ret(((contextBytes(x, context).payloadByte21>>1)&1u)==other);
}

void queryIndexedDefenseAtLeast2000(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (!call(x, native::QueryDefenseGate)){
        x.ret(0);
        return;
    }
    const auto a = x.at<uint32_t>(x.addr(kBattleCoordinateA)), b = x.at<uint32_t>(x.addr(kBattleCoordinateB));
    x.ret((x.addr(kBattleCoordinateB)+0x8000u)&0xFFFF0000u);
    x.ret(static_cast<int32_t>(contextCall(x, native::ReadCalculatedDefense, a, b, x.arg(2), x.arg(3)))>=2000);
}

SwapReg r6b8d0({"libduel_eng.IsEventSixThroughEight", MODULE, 0x6B8D0,
    isEventSixThroughEight});
SwapReg r6c818({"libduel_eng.QueryDuringPhaseTwoOrFour", MODULE, 0x6C818,
    queryDuringPhaseTwoOrFour});
SwapReg r6d6bc({"libduel_eng.AcceptEvent35OrPositiveOwnerQuery", MODULE, 0x6D6BC,
    acceptEvent35OrPositiveOwnerQuery});
SwapReg r6e08c({"libduel_eng.QueryOwnerWhenFixedCardQueryIsZero", MODULE, 0x6E08C,
    queryOwnerWhenFixedCardQueryIsZero});
SwapReg r6f2b8({"libduel_eng.IsEvent22WithOpposingPayloadOwner", MODULE, 0x6F2B8,
    isEvent22WithOpposingPayloadOwner});
SwapReg r6f438({"libduel_eng.DispatchAfterQuery67810To6799C", MODULE, 0x6F438,
    guardedDispatch<native::QueryGate67810, native::Dispatch6799C>});
SwapReg r7163c({"libduel_eng.DispatchAfterQuery67810To71864", MODULE, 0x7163C,
    guardedDispatch<native::QueryGate67810, native::Dispatch71864>});
SwapReg r71820({"libduel_eng.QueryIndexedDefenseAtLeast2000", MODULE, 0x71820,
    queryIndexedDefenseAtLeast2000});
} // namespace
