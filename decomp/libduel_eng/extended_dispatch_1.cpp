/* EU callback contracts: ordered actions and event gates. */
#include "extended_dispatch.h"
namespace {
using namespace duel_eng::extended_dispatch;
constexpr const char *MODULE = "libduel_eng";
void requestRelativeOwner(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), result = call(x, native::Query5B564);
    const auto invert=(ctx(x, context).packedSource>>14)&1u;
    x.ret(invert);
    pair(x, native::RequestBD2E8, owner(x, context)^invert, result);
    x.ret(1);
}
void requestPackedPayload(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), payload = payloadByte21(x, context);
    const uint32_t request=(((payload>>2)&15u)<<8)|((payload>>1)&1u);
    x.ret(request);
    invoke(x, native::Request2DF0C, owner(x, context), request, 1, x.arg(3));
    x.ret(1);
}
void requestUnlessEvent35(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (event(x, x.arg(0))!=35) {
        const auto s = source(x, x.arg(0));
    x.ret(s);
        invoke(x, native::Request2DD64, s&1u, 1, 1, 0);
    }
    x.ret(1);
}
void requestIfQueryAtLeastTwo(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), s = source(x, context);
    x.ret(s);
    if (signedValue(pair(x, native::Query677A4, context, s&1u))<2) {
        x.ret(UINT32_MAX);
        return;
    }
    const auto updated = source(x, context);
    x.ret(updated);
    pair(x, native::Request2DEC4, updated&1u, 2);
    x.ret(1);
}
void requestPositiveQueryCount(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0);
    const auto count = call(x, native::Query5BE3C);
    if (signedValue(count)>0) invoke(x, native::Request2DDDC, owner(x, context), count, 0, 0);
    x.ret(1);
}
void dispatchWithOptionalPreflight(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), argument = x.arg(1), state = word(x, kDispatchWord);
    x.ret(state);
    if (!state) call(x, native::Query5C4A0);
    x.ret(pair(x, native::Dispatch62AC8, context, argument));
}
void dispatchForEventsTwoOrFive(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto e = event(x, x.arg(0));
    if (e!=2 && e!=5) {
        x.ret(1);
        return;
    }
    x.ret(e);
    x.ret(call(x, native::Dispatch610BC));
}
void acceptEventTwoOrOpponentQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0);
    if (event(x, context)==2) {
        x.ret(1);
        return;
    }
    x.ret(1);
    x.ret(pair(x, native::Query6779C, context, 1u-owner(x, context))!=0);
}
SwapReg r5c3f8({"libduel_eng.RequestRelativeOwnerFromContextQuery", MODULE, 0x5C3F8,
    requestRelativeOwner});
SwapReg r5c910({"libduel_eng.DispatchWhenContextQueryEqualsOne", MODULE, 0x5C910,
    chained<native::Query5C4D8, native::Dispatch5DB80, Gate::One>});
SwapReg r5daf4({"libduel_eng.RequestPackedPayloadOwner", MODULE, 0x5DAF4,
    requestPackedPayload});
SwapReg r5dd60({"libduel_eng.RequestUnlessEvent35", MODULE, 0x5DD60,
    requestUnlessEvent35});
SwapReg r5e048({"libduel_eng.RequestIfOwnerQueryAtLeastTwo", MODULE, 0x5E048,
    requestIfQueryAtLeastTwo});
SwapReg r5ff14({"libduel_eng.RequestPositiveContextQueryCount", MODULE, 0x5FF14,
    requestPositiveQueryCount});
SwapReg r600d8({"libduel_eng.DispatchWithOptionalPreflight", MODULE, 0x600D8,
    dispatchWithOptionalPreflight});
SwapReg r61268({"libduel_eng.DispatchForEventsTwoOrFive", MODULE, 0x61268,
    dispatchForEventsTwoOrFive});
SwapReg r62464({"libduel_eng.QuerySelectionThenNormalize", MODULE, 0x62464,
    chained<native::Query5C4A0, native::Query5C440, Gate::Nonzero, true>});
SwapReg r67f34({"libduel_eng.AcceptEventTwoOrOpponentQuery", MODULE, 0x67F34,
    acceptEventTwoOrOpponentQuery});
}
