/* Native live-count traversal of one player zone, shared by the coordinate
 * visitors. The provider is called once per index with (owner, coordinate,
 * index). The count is read again before every iteration and compared
 * unsigned, so a provider that grows or shrinks the zone changes the
 * remaining work. */
#pragma once
#include "callback_frame.h"
#include "card_descriptor.h"
#include "native_call.h"

namespace duel_eng {
namespace zone_traversal {
constexpr uint32_t kCoordinateProvider = offsetOf(0x09F240B4);

enum class Side { Own, Opposite };

struct Visit {
  ZoneStorage zone;
  uint32_t coordinate;
  uint32_t returnSite; // module offset following the provider call
  Side side;
  // Optional signed cap on the index, tested after the count. Zero means none.
  int32_t indexLimit;
};

/** Visit entries of the zone of the argument owner (or of the other owner).
 * Own-side visitors keep the owner in s1 and the index in s0; opposite-side
 * visitors keep the index in s1 and the owner in s0, and pass the full
 * `1 - owner` value to the provider. Both save s0..s2 and ra in a 16-byte
 * frame. A zero count leaves the provider uncalled. */
inline void visitLive(SwapCtx &x, const Visit &visit) {
  CallbackFrame<3> frame(x);
  const bool opposite = visit.side == Side::Opposite;
  const uint32_t owner = opposite ? 1u - x.arg(0) : x.arg(0);
  uint32_t &ownerRegister = x.c->r[opposite ? 16 : 17];
  uint32_t &indexRegister = x.c->r[opposite ? 17 : 16];
  ownerRegister = owner;
  const uint32_t stride = (owner & 1u) * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = stride;
  x.c->r[4] = stride;
  indexRegister = 0;
  const uint32_t record = x.c->r[18] = descriptorPlayerRecord(x, owner);
  for (;;) {
    const uint32_t count = zoneCount(x, record, visit.zone);
    if (visit.indexLimit) {
      x.c->r[3] = count;
      x.c->r[1] = indexRegister < count;
      if (!x.c->r[1])
        break;
      x.c->r[3] = static_cast<int32_t>(indexRegister) < visit.indexLimit;
    } else {
      x.c->r[3] = indexRegister < count;
    }
    if (!x.c->r[3])
      break;
    x.c->r[4] = owner;
    x.c->r[5] = visit.coordinate;
    x.c->r[6] = indexRegister;
    next_callbacks::callAt(x, kCoordinateProvider, offsetOf(visit.returnSite));
    ++indexRegister;
  }
}
} // namespace zone_traversal
} // namespace duel_eng
