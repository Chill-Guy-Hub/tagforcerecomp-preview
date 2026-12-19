/* Shared EU callback queries; the original callees remain policy boundaries. */
#pragma once
#include "effect_context.h"

namespace duel_eng::callback_query {
enum class Result { Zero, Nonzero, Positive, Negative, NotPositive, Nonnegative,
                    LessThanTwo, AtLeastTwo, AtLeastThree, SignedChoice, TwiceBoolean, AlwaysZero, AlwaysOne };
enum class OwnerArg { First, Second };
inline uint32_t evaluate(uint32_t value, Result policy) {
    const int32_t signedValue = static_cast<int32_t>(value);
    switch (policy) {
    case Result::Zero: return value == 0;
    case Result::Nonzero: return value != 0;
    case Result::Positive: return signedValue > 0;
    case Result::Negative: return signedValue < 0;
    case Result::NotPositive: return signedValue <= 0;
    case Result::Nonnegative: return signedValue >= 0;
    case Result::LessThanTwo: return signedValue < 2;
    case Result::AtLeastTwo: return signedValue >= 2;
    case Result::AtLeastThree: return signedValue >= 3;
    case Result::SignedChoice: return value ? 1u : 0xFFFFFFFFu;
    case Result::TwiceBoolean: return value ? 2u : 0u;
    case Result::AlwaysZero: return 0;
    case Result::AlwaysOne: return 1;
    }
    return 0;
}

// The source byte contains more than the owner bit. Several entries
// expose the entire byte to the callee in the result register.
inline uint32_t sourceByte(SwapCtx &x) { return x.at<uint8_t>(x.arg(0) + 2); }
inline uint32_t owner(SwapCtx &x) { return sourceByte(x) & 1u; }
inline uint32_t sourceZoneIndex(uint32_t source) { return (source >> 1) & 31u; }
inline bool sourceOwnerMatchesTurn(SwapCtx &x) {
    return owner(x) == x.at<uint32_t>(x.addr(offsetOf(kDuelTurnPlayer)));
}
inline void sourceOwnerDifferent(SwapCtx &x) { x.ret(!sourceOwnerMatchesTurn(x)); }

// Some callees take the player directly. Others need the original context
// followed by the player. Preserve all remaining arguments in either case.
template<OwnerArg Where>
uint32_t queryPlayer(SwapCtx &x, uint32_t callee, uint32_t player) {
    if constexpr (Where == OwnerArg::First)
        return contextCall(x, callee, player, x.arg(1), x.arg(2), x.arg(3));
    else
        return contextCall(x, callee, x.arg(0), player, x.arg(2), x.arg(3));
}

template<uint32_t Fn, OwnerArg Where, Result Policy>
void ownerQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    const uint32_t result = queryPlayer<Where>(x, Fn, source & 1u);
    x.ret(evaluate(result, Policy));
}

template<uint32_t Fn, uint32_t Criterion, Result Policy>
void ownerCriterion(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    const uint32_t result = contextCall(x, Fn, source & 1u, Criterion, x.arg(2), x.arg(3));
    x.ret(evaluate(result, Policy));
}

// Even a fixed result policy must run the callee for its side effects.
template<uint32_t Fn, Result Policy>
void plainQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t result = contextCall(x, Fn, x.arg(0), x.arg(1), x.arg(2), x.arg(3));
    x.ret(evaluate(result, Policy));
}

template<uint32_t Fn, uint32_t Criterion, Result Policy>
void fixedFirstQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t result = contextCall(x, Fn, Criterion, x.arg(1), x.arg(2), x.arg(3));
    x.ret(evaluate(result, Policy));
}

template<uint32_t Callback, Result Policy>
void callbackQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    constexpr uint32_t queryWithCallback = 0x491C8;
    const uint32_t guestCallback = x.addr(Callback);
    const uint32_t result = contextCall(x, queryWithCallback, x.arg(0), guestCallback, x.arg(2), x.arg(3));
    x.ret(evaluate(result, Policy));
}
} // namespace duel_eng::callback_query
