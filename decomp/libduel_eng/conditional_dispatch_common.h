/* Shared EU callback dispatch contracts. Names on unresolved helpers express
 * caller-side behavior only; consult docs/tf1effects/CONDITIONAL_DISPATCH.md. */
#pragma once
#include "effect_context.h"
#include <stddef.h>
namespace duel_eng::conditional_dispatch {
constexpr uint32_t kPhase = offsetOf(kDuelPhase);
constexpr uint32_t kPlayerRecordWord = offsetOf(kDuelPlayerRecords) + kRecordHandCount;
constexpr uint32_t kRecordStride = kPlayerRecordStride;
constexpr uint32_t kFailure = 0xFFFFFFFFu;
constexpr uint32_t kBattleCoordinateA = 0x10C5A4;
constexpr uint32_t kBattleCoordinateB = 0x10C5C0;
// Names on unresolved helpers express the verified caller-side contract only.
namespace native {
constexpr uint32_t QueryGate15C1C = 0x15C1C, Dispatch15C8C = 0x15C8C, Dispatch15BE0 = 0x15BE0;
constexpr uint32_t QueryGate678B8 = 0x678B8, QueryGate67A50 = 0x67A50, Dispatch5C4D8 = 0x5C4D8;
constexpr uint32_t QueryGate67810 = 0x67810, Dispatch6799C = 0x6799C, Dispatch71864 = 0x71864;
constexpr uint32_t QueryCoordinate = 0x3684, ReadCalculatedAttack = 0xEEA04, ReadCalculatedDefense = 0xEEA44;
constexpr uint32_t RequestOwner = 0x2DF0C, RequestCoordinate = 0xCA7A4;
constexpr uint32_t DispatchLowZone = 0x5C4A0, DispatchHighZone = 0x5D168;
constexpr uint32_t QueryPhaseContext = 0x6FDE4, QueryOwnerSigned = 0xE1F58;
constexpr uint32_t QueryFixedCard = 0xE0F04, QueryOwner = 0xD82B4, QueryDefenseGate = 0x72950;
constexpr uint32_t DispatchEventFive = 0x7256C, DispatchOtherEvent = 0x6DE44;
constexpr uint32_t QueryOwnerCard = 0xDADC0, QuerySourceContext = 0x71724;
constexpr uint32_t EnqueueActionPacket = 0xCD700, RequestContext = 0x78240;
}
struct EffectSourceHalfword { uint16_t cardId; uint16_t packedSource; };
static_assert(offsetof(EffectSourceHalfword, packedSource)==2, "packed source halfword");
struct CallbackSourceBytes {
    uint16_t cardId;
    uint8_t sourceLow;
    uint8_t sourceHigh;
    uint8_t unknown04[17];
    uint8_t payloadByte21;
};
static_assert(offsetof(CallbackSourceBytes, sourceLow)==2, "packed source byte");
static_assert(offsetof(CallbackSourceBytes, payloadByte21)==21, "payload byte");
inline CallbackSourceBytes &contextBytes(SwapCtx &x, uint32_t address) { return x.at<CallbackSourceBytes>(address); }

inline uint32_t source(SwapCtx &x) { return contextBytes(x, x.arg(0)).sourceLow; }
inline uint32_t event(SwapCtx &x) { return (x.at<EffectSourceHalfword>(x.arg(0)).packedSource>>6)&63u; }
inline uint32_t phase(SwapCtx &x) { return x.at<uint32_t>(x.addr(kPhase)); }
inline uint32_t call(SwapCtx &x, uint32_t fn) { return contextCall(x, fn, x.arg(0), x.arg(1), x.arg(2), x.arg(3)); }
inline uint32_t callOwner(SwapCtx &x, uint32_t fn, uint32_t s, uint32_t a1) {
    x.ret(s); return contextCall(x, fn, s&1u, a1, x.arg(2), x.arg(3));
}
/* The second helper sees the original context and second argument, but the
 * other argument registers and r2 left by the first native call. */
template<uint32_t Gate, uint32_t Next, uint32_t Failure = 0>
void guardedDispatch(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0), argument = x.arg(1);
    if (!call(x, Gate)) {
        x.ret(Failure);
        return;
    }
    x.ret(contextCall(x, Next, context, argument, x.arg(2), x.arg(3)));
}
} // namespace duel_eng::conditional_dispatch
