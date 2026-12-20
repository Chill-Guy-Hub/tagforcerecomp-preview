/* EU callback contracts: owner and chained query predicates. */
#include "extended_dispatch.h"
namespace {
using namespace duel_eng::extended_dispatch;
constexpr const char *MODULE = "libduel_eng";
void queryContextAfterOwnerSecondGate(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), arg = x.arg(1), s = source(x, context);
    x.ret(s);
    if (!pair(x, native::Query677A4, context, s&1u)) {
        x.ret(0);
        return;
    }
    x.ret(pair(x, native::Query6A070, context, arg));
}
void isBothPlayerQuerySumAtLeastFour(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0);
    x.ret(1);
    const auto firstResult = first(x, native::QueryE2354, 1u-owner(x, context));
    const auto secondResult = first(x, native::QueryE2354, owner(x, context));
    x.ret(signedValue(firstResult+secondResult)>=4);
}
void compareSourceZoneAndContextQueries(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), s = source(x, context);
    x.ret(s<<26);
    const auto firstResult = pair(x, native::QueryDF2F8, s&1u,(s>>1)&31u);
    const auto secondResult = first(x, native::Query5BEB4, context);
    x.ret(signedValue(firstResult)>=signedValue(secondResult));
}
void isBothPlayerQuerySumPositive(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), s = source(x, context);
    x.ret(s);
    const auto firstResult = first(x, native::QueryE8818, s&1u);
    x.ret(1);
    const auto secondResult = first(x, native::QueryE8818, 1u-owner(x, context));
    x.ret(signedValue(firstResult+secondResult)>0);
}
void queryCardOnOwnersTurn(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), turn = word(x, kTurnPlayer);
    if (turn!=owner(x, context)) {
        x.ret(0);
        return;
    }
    x.ret(turn);
    x.ret(signedValue(invoke(x, native::QueryB8C28, turn, ctx(x, context).cardId, 0, x.arg(3)))>=2);
}
void queryOwnerAfterNonnegativeQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), s = source(x, context);
    x.ret(s);
    if (signedValue(first(x, native::QueryE2D00, s&1u))<0) {
        x.ret(0);
        return;
    }
    const auto updated = source(x, context);
    x.ret(updated);
    x.ret(first(x, native::QueryD8574, updated&1u)!=0);
}
void queryCardAfterContextGate(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0);
    if (!call(x, native::Query67844)) {
        x.ret(0);
        return;
    }
    const auto s = source(x, context);
    x.ret(s);
    x.ret(invoke(x, native::QueryB8C28, s&1u, ctx(x, context).cardId, 0, x.arg(3))!=0);
}
void queryEitherFixedCard(SwapCtx &x) {
    GuestStack frame(x, 16);
    const auto context = x.arg(0), s = source(x, context);
    x.ret(s);
    if (pair(x, native::QueryE950C, s&1u, 5754)) {
        x.ret(1);
        return;
    }
    const auto updated = source(x, context);
    x.ret(updated);
    x.ret(pair(x, native::QueryE950C, updated&1u, 5755)!=0);
}
SwapReg r6e1f4({"libduel_eng.QueryContextAfterOwnerSecondGate", MODULE, 0x6E1F4,
    queryContextAfterOwnerSecondGate});
SwapReg r6e240({"libduel_eng.IsBothPlayerQuerySumAtLeastFour", MODULE, 0x6E240,
    isBothPlayerQuerySumAtLeastFour});
SwapReg r6e814({"libduel_eng.QueryContextThenPredicate6799C", MODULE, 0x6E814,
    chained<native::Query6A070, native::Query6799C, Gate::Nonzero, true>});
SwapReg r6e860({"libduel_eng.Query678B8WhenOwnerRecordGateSet", MODULE, 0x6E860,
    recordGate<native::Query678B8>});
SwapReg r6f990({"libduel_eng.CompareSourceZoneAndContextQueries", MODULE, 0x6F990,
    compareSourceZoneAndContextQueries});
SwapReg r6fce8({"libduel_eng.IsBothPlayerQuerySumPositive", MODULE, 0x6FCE8,
    isBothPlayerQuerySumPositive});
SwapReg r6fd34({"libduel_eng.QueryCardOnOwnersTurn", MODULE, 0x6FD34,
    queryCardOnOwnersTurn});
SwapReg r6fde4({"libduel_eng.QueryOwnerAfterNonnegativeQuery", MODULE, 0x6FDE4,
    queryOwnerAfterNonnegativeQuery});
SwapReg r6fe2c({"libduel_eng.QueryCardAfterContextGate", MODULE, 0x6FE2C,
    queryCardAfterContextGate});
SwapReg r70260({"libduel_eng.QueryEitherFixedCard", MODULE, 0x70260,
    queryEitherFixedCard});
}
