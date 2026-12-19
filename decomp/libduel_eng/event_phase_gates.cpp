/* EU conditional callback dispatch. Exact event/group/phase gates. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
template<uint32_t Fn>
void onlyGroupZero(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (x.at<uint8_t>(x.arg(0)+3)&0x30u) { x.ret(1); return; }
    x.ret(0);
    x.ret(contextCall(x, Fn, x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}

void onlyEmptyPayload(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (x.at<uint32_t>(x.arg(0)+20)) { x.ret(1); return; }
    x.ret(0);
    x.ret(contextCall(x, 0x5C4D8, x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}
template<uint32_t Fn, uint32_t Phase>
void phaseGate(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (x.at<uint32_t>(x.addr(offsetOf(kDuelPhase)))!=Phase) { x.ret(0); return; }
    x.ret(Phase);
    x.ret(contextCall(x, Fn, x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}
SwapReg reg_GroupZero17230({"libduel_eng.Call17230ForGroupZero", MODULE, 0x17268,
    onlyGroupZero<0x17230>});
SwapReg reg_GroupZero15B94({"libduel_eng.Call15B94ForGroupZero", MODULE, 0x19DF0,
    onlyGroupZero<0x15B94>});
SwapReg reg_Event22({"libduel_eng.Call5C820ForEvent22", MODULE, 0x5DD2C,
    dispatchForEvent<22, 0x5C820, EventRule::Only, 1>});
SwapReg reg_UnlessEvent15({"libduel_eng.Call614F0UnlessEvent15", MODULE, 0x5FB84,
    dispatchForEvent<15, 0x614F0, EventRule::Unless, 1>});
SwapReg reg_Event2A({"libduel_eng.Call610BCForEvent2", MODULE, 0x6165C,
    dispatchForEvent<2, 0x610BC, EventRule::Only, 1>});
SwapReg reg_Event15({"libduel_eng.Call602A4ForEvent15", MODULE, 0x6309C,
    dispatchForEvent<15, 0x602A4, EventRule::Only, 1>});
SwapReg reg_EmptyPayload({"libduel_eng.Call5C4D8ForZeroPayload", MODULE, 0x63BB4,
    onlyEmptyPayload});
SwapReg reg_Phase2({"libduel_eng.Call67810ForPhase2", MODULE, 0x687B8,
    phaseGate<0x67810, 2>});
SwapReg reg_Phase3({"libduel_eng.Call678B8ForPhase3", MODULE, 0x6F47C,
    phaseGate<0x678B8, 3>});
SwapReg reg_Event2B({"libduel_eng.Call7263CForEvent2", MODULE, 0x725C4,
    dispatchForEvent<2, 0x7263C, EventRule::Only, 1>});
} // namespace
