/* Shared EU activation context and queue layout. Guest addresses only. */
#pragma once
#include "duel_data.h"
#include <stddef.h>

namespace duel_eng {
struct EffectContext {
    uint16_t cardId;
    uint16_t source; // owner:1, zone:5, event:6, group:2, flag:1, unknown:1
    uint16_t serialAndFlags;
    uint8_t unknown06[14];
    uint32_t payload;
};
static_assert(sizeof(EffectContext) == 24, "EU effect context size");
static_assert(offsetof(EffectContext, source) == 2, "packed source offset");
static_assert(offsetof(EffectContext, serialAndFlags) == 4, "packed serial offset");
static_assert(offsetof(EffectContext, payload) == 20, "payload offset");

namespace context_fn {
constexpr uint32_t NormalizeSerial = offsetOf(0x09F4A5A4);
constexpr uint32_t CheckRequest = offsetOf(0x09ED12E0);
constexpr uint32_t Insert = offsetOf(0x09EB53B0);
constexpr uint32_t ClearBytes = 0xF7644;
constexpr uint32_t CopyBytes = 0xF7650;
}
constexpr uint32_t kPendingContextOffset = 0x10C9E0;
constexpr uint32_t kActiveContextOffset = 0x10CCE0;
constexpr uint32_t kPendingCountOffset = 0x10CE70;
constexpr uint32_t kActiveCountOffset = 0x10CE60;
constexpr uint32_t kActiveContextLimit = 16;
constexpr uint16_t kSourceZoneMask = 0x003E;
constexpr uint16_t kSourceGroupMask = 0x3000;
constexpr uint32_t kContextSerialMask = 0x1FF;

inline uint32_t sourceOwner(const EffectContext &c) { return c.source & 1u; }
inline uint32_t sourceZone(const EffectContext &c) { return (c.source >> 1) & 31u; }
inline uint32_t sourceGroup(const EffectContext &c) { return (c.source & kSourceGroupMask) >> 12; }
inline void setSourceZone(EffectContext &c, uint32_t zone) {
    c.source = uint16_t((c.source & ~kSourceZoneMask) | ((zone & 31u) << 1));
}
inline uint32_t contextAddress(SwapCtx &x, uint32_t offset, uint32_t index) {
    return x.addr(offset + index * sizeof(EffectContext));
}
/* Preserve residual argument registers at native call boundaries. */
inline uint32_t contextCall(SwapCtx &x, uint32_t fn, uint32_t a0, uint32_t a1,
                            uint32_t a2, uint32_t a3) {
    return x.callLocal(fn, a0, a1, a2, a3, x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
// Replace only the first three arguments. The fourth remains live, even
// when a previous callback has changed it.
inline uint32_t callWithThreeArguments(SwapCtx &x, uint32_t callee, uint32_t first, uint32_t second, uint32_t third) {
    return duel_eng::contextCall(x, callee, first, second, third, x.arg(3));
}

inline uint32_t normalizeEffectSerial(SwapCtx &x, uint32_t request, uint32_t serial) {
    if ((serial & 0xFFFFu) >> 1)
        return serial;
    return contextCall(x, context_fn::NormalizeSerial, request >> 31,
                       request & 0xFFFFu, x.arg(2), x.arg(3)) & 0xFFFFu;
}
} // namespace duel_eng
