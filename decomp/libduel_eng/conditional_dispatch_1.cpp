/* EU callback dispatch group 1. See the accompanying contract and test. */
#include "conditional_dispatch_common.h"
namespace {
using namespace duel_eng::conditional_dispatch;
using duel_eng::contextCall;
constexpr const char *MODULE = "libduel_eng";

void queryIndexedAttackBelow2400(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t index = callOwner(x, native::QueryCoordinate, source(x), 0);
    if (index==kFailure){
        x.ret(0);
        return;
    }
    const uint32_t coordinate = index&255u;
    x.ret(static_cast<int32_t>(contextCall(x, native::ReadCalculatedAttack, coordinate, coordinate, x.arg(2), x.arg(3)))<2400);
}

void requestOwnerUnlessEvent35(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (event(x)!=35){const uint32_t s = source(x);x.ret(s);contextCall(x, native::RequestOwner, s&1u, 0xFFFF, 1, x.arg(3));}
    x.ret(1);
}

void requestCoordinateOnEvent2(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (event(x)==2){const uint32_t s = source(x);x.ret(s<<26);contextCall(x, native::RequestCoordinate, s&1u,(s>>1)&31u, x.arg(2), x.arg(3));}
    x.ret(1);
}

void dispatchBySourceZone(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t zone=(source(x)>>1)&31u;
    x.ret(zone);
    x.ret(call(x, zone<5?native::DispatchLowZone:native::DispatchHighZone));
}

SwapReg r174b0({"libduel_eng.DispatchAfterQuery15C1CTo15C8C", MODULE, 0x174B0,
    guardedDispatch<native::QueryGate15C1C, native::Dispatch15C8C>});
SwapReg r182d8({"libduel_eng.QueryIndexedAttackBelow2400", MODULE, 0x182D8,
    queryIndexedAttackBelow2400});
SwapReg r1ba9c({"libduel_eng.DispatchAfterQuery15C1CTo15BE0", MODULE, 0x1BA9C,
    guardedDispatch<native::QueryGate15C1C, native::Dispatch15BE0>});
SwapReg r5cb30({"libduel_eng.RequestOwnerUnlessEvent35", MODULE, 0x5CB30,
    requestOwnerUnlessEvent35});
SwapReg r5d124({"libduel_eng.RequestCoordinateOnEvent2", MODULE, 0x5D124,
    requestCoordinateOnEvent2});
SwapReg r5db3c({"libduel_eng.DispatchAfterQuery678B8OrFailure", MODULE, 0x5DB3C,
    guardedDispatch<native::QueryGate678B8, native::Dispatch5C4D8, kFailure>});
SwapReg r5fbc0({"libduel_eng.DispatchBySourceZone", MODULE, 0x5FBC0,
    dispatchBySourceZone});
SwapReg r6052c({"libduel_eng.DispatchAfterQuery67A50OrFailure", MODULE, 0x6052C,
    guardedDispatch<native::QueryGate67A50, native::Dispatch5C4D8, kFailure>});
} // namespace
