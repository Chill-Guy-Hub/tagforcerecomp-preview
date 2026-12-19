/* EU context callbacks; preserve native call and return contracts. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
template<uint32_t Fn, OwnerArg Where, Result Policy>
void oppositeQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = 1u-owner(x);
    x.ret(1);
    const uint32_t result = queryPlayer<Where>(x, Fn, side);
    x.ret(evaluate(result, Policy));
}
void countAtLeastTwoMode(SwapCtx &x) {
    GuestStack frame(x, 16);
    x.ret(static_cast<int32_t>(contextCall(x, 0x49118, x.arg(0), x.arg(1), x.arg(2), x.arg(3)))>=2?2:0);
}
void serialListCountMode(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t packed = x.at<uint16_t>(x.arg(0)+4), id = x.at<uint16_t>(x.arg(0));
    x.ret(packed << 17);
    x.ret(static_cast<int32_t>(contextCall(x, 0xDB238, serialFromFlags(packed), id, x.arg(2), x.arg(3)))>=3?1:2);
}
template<Result Policy>
void handSerialQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t packed = x.at<uint16_t>(x.arg(0)+4), id = x.at<uint16_t>(x.arg(0)), side = owner(x);
    x.ret(packed << 17);
    x.ret(evaluate(contextCall(x, 0xDAF0C, side, 11, id, serialFromFlags(packed)), Policy));
}
void sourceCoordinateSentinel(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source << 26);
    x.ret(uint16_t(contextCall(x, 0xDA350, source & 1u, sourceZoneIndex(source), x.arg(2), x.arg(3)))==0xFFFFu);
}
void selectedCoordinateQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), side = source & 1u;
    const uint32_t selected = selectedPlayer(x, side);
    x.ret(source << 26);
    x.ret(contextCall(x, 0xE2F08, selected, side, sourceZoneIndex(source), x.arg(3))!=0);
}
void serialMode5Query(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t packed = x.at<uint16_t>(x.arg(0)+4), side = owner(x);
    x.ret(packed << 17);
    x.ret(x.callLocal(0x675CC, side, 5, serialFromFlags(packed), 0, 0, x.arg(5), x.arg(6), x.arg(7))!=0);
}
SwapReg reg_IsOpponentEA174Nonnegative({"libduel_eng.IsOpponentEA174Nonnegative", MODULE, 0x6AE98,
    oppositeQuery<0xEA174, OwnerArg::First, Result::Nonnegative>});
SwapReg reg_IsOpponentE2354Nonzero({"libduel_eng.IsOpponentE2354Nonzero", MODULE, 0x6DC10,
    oppositeQuery<0xE2354, OwnerArg::First, Result::Nonzero>});
SwapReg reg_IsContextOpponent6779CNonzero({"libduel_eng.IsContextOpponent6779CNonzero", MODULE, 0x750C8,
    oppositeQuery<0x6779C, OwnerArg::Second, Result::Nonzero>});
SwapReg reg_Map49118AtLeastTwoToTwo({"libduel_eng.Map49118AtLeastTwoToTwo", MODULE, 0x67FB0,
    countAtLeastTwoMode});
SwapReg reg_MapSerialListCountToOneOrTwo({"libduel_eng.MapSerialListCountToOneOrTwo", MODULE, 0x6C42C,
    serialListCountMode});
SwapReg reg_IsOwnerHandSerialQueryZero({"libduel_eng.IsOwnerHandSerialQueryZero", MODULE, 0x7074C,
    handSerialQuery<Result::Zero>});
SwapReg reg_IsOwnerHandSerialQueryNonzero({"libduel_eng.IsOwnerHandSerialQueryNonzero", MODULE, 0x758A4,
    handSerialQuery<Result::Nonzero>});
SwapReg reg_IsSourceCoordinateDA350Sentinel({"libduel_eng.IsSourceCoordinateDA350Sentinel", MODULE, 0x77908,
    sourceCoordinateSentinel});
SwapReg reg_IsSelectedCoordinateE2F08Nonzero({"libduel_eng.IsSelectedCoordinateE2F08Nonzero", MODULE, 0x6D2AC,
    selectedCoordinateQuery});
SwapReg reg_IsOwnerSerialMode5Nonzero({"libduel_eng.IsOwnerSerialMode5Nonzero", MODULE, 0x6A1F0,
    serialMode5Query});
} // namespace
