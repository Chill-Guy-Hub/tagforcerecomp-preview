/* EU native callback contracts; preserve original helper boundaries. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void requestGlobalMode17(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t address = x.addr(0x111CDC);
    x.ret((address+0x8000u)&0xFFFF0000u);
    contextCall(x, 0xC0AF4, x.at<uint32_t>(address), 17, 1, x.arg(3));
    x.ret(1);
}
void requestNegatedQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    const uint32_t value = contextCall(x, 0x5BEB4, context, x.arg(1), x.arg(2), x.arg(3));
    const uint32_t source = x.at<uint8_t>(context+2);
    x.ret(source << 26);
    contextCall(x, 0xC4F70, source & 1u, sourceZoneIndex(source), 0u-value, x.arg(3));
    x.ret(1);
}
void runTwoRequests(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0), second = x.arg(1);
    contextCall(x, 0x5C3F8, context, second, x.arg(2), x.arg(3));
    contextCall(x, 0x5C4A0, context, second, x.arg(2), x.arg(3));
    x.ret(1);
}
template<bool Zone>
void runSourceThenRequest(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    contextCall(x, 0x5C4A0, context, x.arg(1), x.arg(2), x.arg(3));
    const uint32_t source = x.at<uint8_t>(context+2);
    x.ret(Zone?source << 26:source);
    if (Zone) contextCall(x, 0xC51A0, source & 1u, sourceZoneIndex(source), 0xFFFFFFFFu, x.arg(3));
    else contextCall(x, 0x2DD64, source & 1u, 1, 0, 1);
    x.ret(1);
}
void requestOpponentModeZero(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    x.ret(side);
    contextCall(x, 0xC0AF4, 1u-side, 0, 1, x.arg(3));
    x.ret(0);
}
void requestOpponentThen60(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    x.ret(side);
    contextCall(x, 0xC0528, 1u-side, 1, x.arg(2), x.arg(3));
    contextCall(x, 0xC08B0, 60, x.arg(1), x.arg(2), x.arg(3));
    x.ret(0);
}
void runThenOwnerModeZero(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0);
    contextCall(x, 0x780D8, context, x.arg(1), x.arg(2), x.arg(3));
    const uint32_t source = x.at<uint8_t>(context+2);
    x.ret(source);
    contextCall(x, 0xC0AF4, source & 1u, 0, 1, x.arg(3));
    x.ret(0);
}
void requestOpponentMonsterMask(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t mask = 31u<<(16u*(1u-owner(x)));
    x.ret(31);
    contextCall(x, 0xCA5FC, x.arg(0), mask, x.arg(2), x.arg(3));
    x.ret(0);
}
void requestOpponentModeOne(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    x.ret(side);
    contextCall(x, 0xBEFEC, 1u-side, 1, 1, x.arg(3));
    x.ret(0);
}
SwapReg reg_RequestGlobalPlayerMode17({"libduel_eng.RequestGlobalPlayerMode17", MODULE, 0x5C728,
    requestGlobalMode17});
SwapReg reg_RequestSourceWithNegatedQuery({"libduel_eng.RequestSourceWithNegatedQuery", MODULE, 0x5FC58,
    requestNegatedQuery});
SwapReg reg_Run5C3F8Then5C4A0({"libduel_eng.Run5C3F8Then5C4A0", MODULE, 0x5FF5C,
    runTwoRequests});
SwapReg reg_RunSourceThen2DD64({"libduel_eng.RunSourceThen2DD64", MODULE, 0x5FFF0,
    runSourceThenRequest<false>});
SwapReg reg_RunSourceThenC51A0({"libduel_eng.RunSourceThenC51A0", MODULE, 0x62D7C,
    runSourceThenRequest<true>});
SwapReg reg_RequestOpponentModeZero({"libduel_eng.RequestOpponentModeZero", MODULE, 0x84748,
    requestOpponentModeZero});
SwapReg reg_RequestOpponentThenCommand60({"libduel_eng.RequestOpponentThenCommand60", MODULE, 0x84870,
    requestOpponentThen60});
SwapReg reg_Run780D8ThenOwnerModeZero({"libduel_eng.Run780D8ThenOwnerModeZero", MODULE, 0x89928,
    runThenOwnerModeZero});
SwapReg reg_RequestOpponentMonsterMask({"libduel_eng.RequestOpponentMonsterMask", MODULE, 0x8EFFC,
    requestOpponentMonsterMask});
SwapReg reg_RequestOpponentBEFECModeOne({"libduel_eng.RequestOpponentBEFECModeOne", MODULE, 0x91BEC,
    requestOpponentModeOne});
} // namespace
