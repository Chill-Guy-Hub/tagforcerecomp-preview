/* EU native callback contracts; preserve original helper boundaries. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void gatedOwnerNegative(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    if (!contextCall(x, 0xC8D0, context, x.arg(1), x.arg(2), x.arg(3))) {
        x.ret(0);
        return;
    }
    const uint32_t source = x.at<uint8_t>(context+2);
    x.ret(source);
    x.ret(evaluate(contextCall(x, 0x5DEC, source & 1u, x.arg(1), x.arg(2), x.arg(3)), Result::Negative));
}
void gateOpponentCount(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    if (!contextCall(x, 0xB6DC, context, x.arg(1), x.arg(2), x.arg(3))) {
        x.ret(0);
        return;
    }
    x.ret(1);
    x.ret(contextCall(x, 0xE99DC, 1u-(x.at<uint8_t>(context+2)&1u), x.arg(1), x.arg(2), x.arg(3)));
}
template<Result Policy>
void queryContextIdWithMode(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    const uint32_t mode = contextCall(x, 0xA4394, context, x.arg(1), x.arg(2), x.arg(3));
    x.ret(evaluate(contextCall(x, 0xB8C28, x.at<uint8_t>(context+2)&1u, x.at<uint16_t>(context), mode, x.arg(3)), Policy));
}
void eventFiveOwnerQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (sourceEventCode(x)!=5) {
        x.ret(1);
        return;
    }
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(evaluate(contextCall(x, 0xE38C4, source & 1u, x.arg(1), x.arg(2), x.arg(3)), Result::Positive));
}
void writeCoordinateResult(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0), source = sourceByte(x);
    x.ret(source << 26);
    const uint32_t result = contextCall(x, 0xDF2F8, source & 1u, sourceZoneIndex(source), x.arg(2), x.arg(3));
    x.at<uint16_t>(context+12)=uint16_t(result);
    x.ret(evaluate(result, Result::Positive));
}
void gateThenCount(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    if (!contextCall(x, 0x71284, context, x.arg(1), x.arg(2), x.arg(3))) {
        x.ret(0);
        return;
    }
    x.ret(evaluate(contextCall(x, 0x49118, context, x.arg(1), x.arg(2), x.arg(3)), Result::AtLeastTwo));
}
void eventFiveForward(SwapCtx &x) {
    GuestStack frame(x, 16);
    if (sourceEventCode(x)!=5) {
        x.ret(1);
        return;
    }
    x.ret(5);
    x.ret(contextCall(x, 0x72BB8, x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}
void nonzeroModeForward(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t mode = x.at<uint16_t>(x.arg(0)+12);
    if (!mode){
        x.ret(0);
        return;
    } x.ret(mode);
    x.ret(contextCall(x, 0x810C4, x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}
SwapReg reg_QueryOpponentAfterB6DCGate({"libduel_eng.QueryOpponentAfterB6DCGate", MODULE, 0xBFE8,
    gateOpponentCount});
SwapReg reg_QueryOwnerNegativeAfterC8D0Gate({"libduel_eng.QueryOwnerNegativeAfterC8D0Gate", MODULE, 0xC990,
    gatedOwnerNegative});
SwapReg reg_IsContextIdModeCountPositive({"libduel_eng.IsContextIdModeCountPositive", MODULE, 0x15BE0,
    queryContextIdWithMode<Result::Positive>});
SwapReg reg_IsContextIdModeCountAtLeastTwo({"libduel_eng.IsContextIdModeCountAtLeastTwo", MODULE, 0x19D80,
    queryContextIdWithMode<Result::AtLeastTwo>});
SwapReg reg_IsContextIdModeCountNonzero({"libduel_eng.IsContextIdModeCountNonzero", MODULE, 0x67A50,
    queryContextIdWithMode<Result::Nonzero>});
SwapReg reg_QueryOwnerE38C4ForEventFive({"libduel_eng.QueryOwnerE38C4ForEventFive", MODULE, 0x720F4,
    eventFiveOwnerQuery});
SwapReg reg_StoreCoordinateQueryHalfword12({"libduel_eng.StoreCoordinateQueryHalfword12", MODULE, 0x73B04,
    writeCoordinateResult});
SwapReg reg_Query49118AtLeastTwoAfter71284({"libduel_eng.Query49118AtLeastTwoAfter71284", MODULE, 0x7652C,
    gateThenCount});
SwapReg reg_Call72BB8ForEventFive({"libduel_eng.Call72BB8ForEventFive", MODULE, 0x7723C,
    eventFiveForward});
SwapReg reg_Call810C4ForNonzeroMode({"libduel_eng.Call810C4ForNonzeroMode", MODULE, 0x8E608,
    nonzeroModeForward});
} // namespace
