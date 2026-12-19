/* EU context-derived query criteria. Numeric selectors retain their native meaning. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void owner3440(SwapCtx &x) { ownerCriterion<0x3440, 0, Result::Nonnegative>(x); }
void ownerEffectFF8(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(evaluate(contextCall(x, 0xE0C90, source & 1u, 0xFF8, 0xFFFFFFFFu, x.arg(3)), Result::Positive));
}
void context646C(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(evaluate(contextCall(x, 0x646C, x.arg(0), source & 1u, 0xFFFFFFFFu, 0), Result::Nonnegative));
}
/* The context ID is the full halfword, not a masked field descriptor. */
template<uint32_t Fn, bool FixedMode> void noHandContextEffect(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), id = x.at<uint16_t>(x.arg(0));
    x.ret(source);
    const uint32_t mode = FixedMode ? 2u : x.arg(3);
    x.ret(contextCall(x, Fn, source & 1u, 11, id, mode)==0);
}
void ownerFieldCount(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(evaluate(contextCall(x, 0xE367C, source & 1u, 0, 1, 0), Result::Positive));
}
void ownerHandEffect1846(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(contextCall(x, 0xDADC0, source & 1u, 11, 0x1846, x.arg(3))!=0);
}
void sourceZoneEffect(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x), id = x.at<uint16_t>(x.arg(0));
    x.ret(source << 26);
    x.ret(contextCall(x, 0xDADC0, source & 1u, sourceZoneIndex(source), id, x.arg(3))!=0);
}
SwapReg reg_Owner3440Nonnegative({"libduel_eng.IsOwner3440Mode0Nonnegative", MODULE, 0x17194,
    owner3440});
SwapReg reg_OwnerEffectFF8({"libduel_eng.HasOwnerActiveEffectFF8", MODULE, 0x18E7C,
    ownerEffectFF8});
SwapReg reg_Context646C({"libduel_eng.IsContext646CNonnegative", MODULE, 0x190BC,
    context646C});
SwapReg reg_NoHandContextEffect({"libduel_eng.HasNoHandContextEffect", MODULE, 0x19DC0,
    noHandContextEffect<0xDADC0, false>});
SwapReg reg_NoField19FD({"libduel_eng.IsOwnerE2040Criterion19FDZero", MODULE, 0x1B968,
    ownerCriterion<0xE2040, 0x19FD, Result::Zero>});
SwapReg reg_OwnerFieldCount({"libduel_eng.IsOwnerE367CMode1Positive", MODULE, 0x1B710,
    ownerFieldCount});
SwapReg reg_OwnerE345CAtLeastTwo({"libduel_eng.IsOwnerE345CAtLeastTwo", MODULE, 0x6C54C,
    ownerCriterion<0xE345C, 0xFFFFFFFFu, Result::AtLeastTwo>});
SwapReg reg_OwnerHandEffect1846({"libduel_eng.HasOwnerHandEffect1846", MODULE, 0x6DF8C,
    ownerHandEffect1846});
SwapReg reg_NoHandContextEffectMode2({"libduel_eng.HasNoHandContextEffectMode2", MODULE, 0x70598,
    noHandContextEffect<0xDAF9C, true>});
SwapReg reg_SourceZoneEffect({"libduel_eng.HasSourceZoneContextEffect", MODULE, 0x72BB8,
    sourceZoneEffect});
} // namespace
