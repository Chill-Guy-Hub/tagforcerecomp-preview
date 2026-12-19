/* EU native callback contracts; preserve original helper boundaries. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
// Forward the native result, retaining the tested value in r2 at the call.
void dispatch(SwapCtx &x, uint32_t fn, uint32_t r2) {
    x.ret(r2);
    x.ret(contextCall(x, fn, x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}
void byGlobalOwner(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t value = x.at<uint32_t>(x.addr(0x10C384));
    dispatch(x, value==x.arg(0)?0x12D8:0x1348, value);
}
template<uint32_t Offset, bool Halfword, uint32_t Nonzero, uint32_t Zero>
void byContextValue(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t value = Halfword?x.at<uint16_t>(x.arg(0)+Offset):x.at<uint8_t>(x.arg(0)+Offset);
    dispatch(x, value?Nonzero:Zero, value);
}
void byContextOwner(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    dispatch(x, x.arg(1)==side?0x5AC88:0x5A61C, side);
}
void bySourceFlag(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t flag = x.at<uint8_t>(x.arg(0)+3)>>7;
    dispatch(x, flag?0x52BA8:0x54AF4, flag);
}

void byOtherTurn(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    if(sourceOwnerMatchesTurn(x)) x.ret(0); else dispatch(x, 0x678B8, side);
}
void byGroupTwo(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (((x.at<uint8_t>(x.arg(0)+3)>>4)&3u)==2) dispatch(x, 0x83BE8, 2); else x.ret(0);
}
SwapReg reg_DispatchByNativeWord10C384({"libduel_eng.DispatchByNativeWord10C384", MODULE, 0x143C,
    byGlobalOwner});
SwapReg reg_DispatchByContextByte7({"libduel_eng.DispatchByContextByte7", MODULE, 0x55FBC,
    byContextValue<7, false, 0x50A34, 0x51340>});
SwapReg reg_DispatchByContextHalfword10({"libduel_eng.DispatchByContextHalfword10", MODULE, 0x56A18,
    byContextValue<10, true, 0x52888, 0x53C10>});
SwapReg reg_DispatchByContextOwner({"libduel_eng.DispatchByContextOwner", MODULE, 0x5A5E0,
    byContextOwner});
SwapReg reg_DispatchBySourceFlag7({"libduel_eng.DispatchBySourceFlag7", MODULE, 0x5B3F0,
    bySourceFlag});
SwapReg reg_Call68884UnlessEvent15({"libduel_eng.Call68884UnlessEvent15", MODULE, 0x6F1B4,
    dispatchForEvent<15, 0x68884, EventRule::Unless, 1>});
SwapReg reg_Call678B8OutsideOwnerTurn({"libduel_eng.Call678B8OutsideOwnerTurn", MODULE, 0x6F75C,
    byOtherTurn});
SwapReg reg_Call687F0UnlessEvent2({"libduel_eng.Call687F0UnlessEvent2", MODULE, 0x73C8C,
    dispatchForEvent<2, 0x687F0, EventRule::Unless, 2>});
SwapReg reg_Call83BE8ForGroupTwo({"libduel_eng.Call83BE8ForGroupTwo", MODULE, 0x82AD0,
    byGroupTwo});
SwapReg reg_Call85CD8ForEvent13({"libduel_eng.Call85CD8ForEvent13", MODULE, 0x8CF3C,
    dispatchForEvent<13, 0x85CD8, EventRule::Only, 0>});
} // namespace
