/* EU context callbacks; preserve native call and return contracts. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
template<uint32_t Fn, bool ZeroThird, Result Policy>
void opponentOne(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    x.ret(side);
    x.ret(evaluate(contextCall(x, Fn, 1u-side, 1, ZeroThird?0:x.arg(2), x.arg(3)), Policy));
}
void contextOpponentMode1(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    x.ret(side);
    x.ret(contextCall(x, 0x6B2C, x.arg(0), 1u-side, 1, x.arg(3))!=0);
}
template<uint32_t Fn, Result Policy, uint32_t Criterion = 0, bool Packed = false>
void coordinateQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), side = source & 1u, zone = sourceZoneIndex(source);
    const uint32_t coordinate = side|(zone<<8);
    x.ret(Packed?coordinate:source << 26);
    x.ret(evaluate(contextCall(x, Fn, side, Packed?coordinate:zone, Criterion?Criterion:x.arg(2), x.arg(3)), Policy));
}
void opponent1102(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    x.ret(1);
    x.ret(evaluate(contextCall(x, 0xE0988, 1u-side, 0x1102, x.arg(2), x.arg(3)), Result::Nonnegative));
}
template<int32_t Threshold>
void ownerIdCount(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), id = x.at<uint16_t>(x.arg(0));
    x.ret(source);
    x.ret(static_cast<int32_t>(contextCall(x, 0xB8C28, source & 1u, id, 0, x.arg(3)))>=Threshold);
}
SwapReg reg_IsOpponentE270CMode1Nonzero({"libduel_eng.IsOpponentE270CMode1Nonzero", MODULE, 0x16198,
    opponentOne<0xE270C, false, Result::Nonzero>});
SwapReg reg_IsOpponentE2580Mode1Positive({"libduel_eng.IsOpponentE2580Mode1Positive", MODULE, 0x17354,
    opponentOne<0xE2580, true, Result::Positive>});
SwapReg reg_IsContextOpponent6B2CMode1Nonzero({"libduel_eng.IsContextOpponent6B2CMode1Nonzero", MODULE, 0x1B470,
    contextOpponentMode1});
SwapReg reg_IsSourceCoordinateDF1D4AtLeastTwo({"libduel_eng.IsSourceCoordinateDF1D4AtLeastTwo", MODULE, 0x1BB08,
    coordinateQuery<0xDF1D4, Result::AtLeastTwo>});
SwapReg reg_IsSourceCoordinateEffectFB6Zero({"libduel_eng.IsSourceCoordinateEffectFB6Zero", MODULE, 0x67810,
    coordinateQuery<0xDADC0, Result::Zero, 0xFB6>});
SwapReg reg_IsSourcePackedCoordinateE345CPositive({"libduel_eng.IsSourcePackedCoordinateE345CPositive", MODULE, 0x67C40,
    coordinateQuery<0xE345C, Result::Positive, 0, true>});
SwapReg reg_IsOpponentE0988Criterion1102Nonnegative({"libduel_eng.IsOpponentE0988Criterion1102Nonnegative", MODULE, 0x67F7C,
    opponent1102});
SwapReg reg_IsOwnerIdB8C28AtLeastFive({"libduel_eng.IsOwnerIdB8C28AtLeastFive", MODULE, 0x6A4A8,
    ownerIdCount<5>});
SwapReg reg_IsOwnerIdB8C28AtLeastTwo({"libduel_eng.IsOwnerIdB8C28AtLeastTwo", MODULE, 0x6CA9C,
    ownerIdCount<2>});
SwapReg reg_IsOwnerIdB8C28AtLeastTwoAt705CC({"libduel_eng.IsOwnerIdB8C28AtLeastTwoAt705CC", MODULE, 0x705CC,
    ownerIdCount<2>});
} // namespace
