/* EU callback contracts: event and slot predicates. */
#include "extended_dispatch.h"
namespace {
using namespace duel_eng::extended_dispatch;
constexpr const char *MODULE = "libduel_eng";
void queryWhenCardCountNonpositive(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), argument = x.arg(1);
    if (signedValue(first(x, native::QueryFixedCard, 4859))>0) {
        x.ret(0);
        return;
    }
    x.ret(pair(x, native::Query67910, context, argument));
}
void isEvent18WithPayloadAndOtherSide(SwapCtx &x) {
    const auto context = x.arg(0);
    x.ret(event(x, context)==18 && ctx(x, context).payload!=0 && word(x, kBattleSide)!=owner(x, context));
}
void isEvent25WithOpposingPayloadAndPhase(SwapCtx &x) {
    const auto context = x.arg(0);
    x.ret(event(x, context)==25 && ((payloadByte21(x, context)>>1)&1u)!=owner(x, context) && word(x, kPhase)!=0);
}
void hasEitherPlayerQuerySum(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto firstResult = invoke(x, native::QueryE2580, 0, 1, 0, x.arg(3));
    const auto secondResult = invoke(x, native::QueryE2580, 1, 1, 0, x.arg(3));
    x.ret(firstResult+secondResult!=0);
}
void isOwnerCardQueryPositiveExceptEvent35(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0);
    if (event(x, context)==35) {
        x.ret(0);
        return;
    }
    const auto s = source(x, context);
    x.ret(s);
    x.ret(signedValue(pair(x, native::QueryE1AB0, s&1u, 4041))>0);
}
template<bool Empty>
void slotIdPredicate(SwapCtx &x) {
    const auto context = x.arg(0);
    const auto id = x.at<uint16_t>(x.addr(kSlotId+owner(x, context)*kRecordStride+zone(x, context)*kSlotStride));
    x.ret(Empty?id==0:id!=0);
}
void queryOwnerThenZone(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), s = source(x, context);
    x.ret(s);
    if (!first(x, native::QueryD8574, s&1u)) {
        x.ret(0);
        return;
    }
    const auto updated = source(x, context);
    x.ret(updated<<26);
    x.ret(pair(x, native::QueryE8644, updated&1u,(updated>>1)&31u)!=0);
}
void queryOwnerThenCard(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), s = source(x, context);
    x.ret(s);
    if (!first(x, native::QueryD8574, s&1u)) {
        x.ret(0);
        return;
    }
    const auto updated = source(x, context);
    x.ret(updated);
    x.ret(invoke(x, native::QueryB8C28, updated&1u, ctx(x, context).cardId, 0, x.arg(3))!=0);
}
SwapReg r68f08({"libduel_eng.QueryContextWhenFixedCardCountNonpositive", MODULE, 0x68F08,
    queryWhenCardCountNonpositive});
SwapReg r6a070({"libduel_eng.IsEvent18WithPayloadAndOtherSide", MODULE, 0x6A070,
    isEvent18WithPayloadAndOtherSide});
SwapReg r6a934({"libduel_eng.IsEvent25WithOpposingPayloadAndPhase", MODULE, 0x6A934,
    isEvent25WithOpposingPayloadAndPhase});
SwapReg r6aec8({"libduel_eng.HasEitherPlayerQuerySum", MODULE, 0x6AEC8,
    hasEitherPlayerQuerySum});
SwapReg r6c168({"libduel_eng.IsOwnerCardQueryPositiveExceptEvent35", MODULE, 0x6C168,
    isOwnerCardQueryPositiveExceptEvent35});
SwapReg r6c5d4({"libduel_eng.IsSourceSlotIdZero", MODULE, 0x6C5D4,
    slotIdPredicate<true>});
SwapReg r6c620({"libduel_eng.IsSourceSlotIdNonzero", MODULE, 0x6C620,
    slotIdPredicate<false>});
SwapReg r6c7c8({"libduel_eng.QueryOwnerThenSourceZone", MODULE, 0x6C7C8,
    queryOwnerThenZone});
SwapReg r6c9a4({"libduel_eng.QueryOwnerThenContextCard", MODULE, 0x6C9A4,
    queryOwnerThenCard});
SwapReg r6ce90({"libduel_eng.QueryContextThenPredicate67844", MODULE, 0x6CE90,
    chained<native::Query67910, native::Query67844, Gate::Nonzero, true>});
}
