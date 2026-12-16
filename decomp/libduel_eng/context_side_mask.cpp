/* EU context-side mask. Numeric ID families describe verified native results.
 */
#include "callback_frame.h"
#include "native_call.h"
#include <algorithm>
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t DecodeTarget = offsetOf(0x09F0E8AC);
constexpr uint32_t QueryPayload = 0xFC150;
} // namespace fn
constexpr uint16_t kOneIds[]{
    6811, 6763, 6756, 6745, 6744, 6722, 6674, 6659, 6615, 6521, 6516,
    6515, 6513, 6511, 6481, 6468, 6456, 6439, 6431, 6348, 6308, 6293,
    6273, 6272, 6266, 6244, 6213, 6205, 6176, 6135, 6129, 6071, 6050,
    6037, 6028, 6026, 6024, 5993, 5957, 5908, 5880, 5845, 5820, 5800,
    5796, 5775, 5732, 5711, 5706, 5688, 5681, 5680, 5654, 5515, 5494,
    5485, 5482, 5367, 5366, 5359, 5354, 5330, 5313, 5287, 5259, 5190,
    5109, 5002, 4989, 4966, 4953, 4756, 4434, 4408, 4205, 4108};
constexpr uint16_t kTwoIds[]{6644, 5629, 5606, 5351, 5256, 5181, 4985};
constexpr uint16_t kThreeIds[]{6544, 5371, 5360, 5430, 4965};
constexpr uint16_t kZeroIds[]{6805, 6661, 6033, 5522, 5519, 5141,
                              4774, 6577, 6542, 6492, 5907, 5757,
                              5673, 5649, 5648, 5189, 5118};
constexpr uint16_t kGroupTwoIds[]{6825, 6042, 5449, 5207,
                                  5202, 5196, 5193, 4923};
constexpr uint16_t kGroupOneIds[]{6524, 6271, 5428};
/** Membership has no gameplay interpretation. The arrays group literal native
 * result contracts; they are not a database of card classes or effect names. */
template <size_t N> bool contains(const uint16_t (&ids)[N], uint32_t card) {
  return std::find(std::begin(ids), std::end(ids), card) != std::end(ids);
}
/** Accumulate relative owner bits for every currently advertised target.
 * DecodeTarget receives the saved context and zero-based ordinal. Only returned
 * zone byte14 contributes. Compare source owner bit with the full returned low
 * byte, not its low bit. Reload target count and owner after each native call.
 * All native residual args/clobbers remain live at the next decode boundary. */
void collectTargetSides(SwapCtx &x) {
  x.c->r[17] = 0;
  x.c->r[16] = 0;
  while (true) {
    x.c->r[2] = x.at<uint8_t>(x.c->r[18] + 6);
    x.c->r[2] = x.c->r[16] < x.c->r[2];
    if (!x.c->r[2])
      return;
    x.c->r[4] = x.c->r[18];
    x.c->r[5] = x.c->r[16];
    ctx::callAt(x, fn::DecodeTarget, offsetOf(0x09F493B4));
    x.c->r[4] = x.c->r[2] & 255u;
    x.c->r[3] = (x.c->r[2] >> 8) & 255u;
    x.c->r[2] = 14;
    if (x.c->r[3] == 14) {
      x.c->r[2] = ctx::owner(x, x.c->r[18]) != x.c->r[4] ? 2 : 1;
      x.c->r[17] |= x.c->r[2];
    }
    ++x.c->r[16];
  }
}
/** Add one verified conditional contribution to the accumulated mask.
 * Group conditions only add bit0, never replace an existing bit1. Card5766
 * tests the full halfword at +12 for equality2. Card4794 compares byte21 bit1
 * against current owner and adds bit0/bit1 accordingly, preserving r3 residue.
 */
void addConditionalSide(SwapCtx &x, uint32_t card) {
  const auto address = x.c->r[18];
  if (card == 4794) {
    x.c->r[3] = (ctx::payload21(x, address) >> 1) & 1u;
    x.c->r[2] = ctx::owner(x, address) == x.c->r[3] ? 1 : 2;
  } else if (card == 5766) {
    x.c->r[2] = x.at<uint16_t>(address + 12) == 2;
  } else {
    const auto wanted = contains(kGroupOneIds, card) ? 1u : 2u;
    x.c->r[2] = ((ctx::sourceHigh(x, address) >> 4) & 3u) == wanted;
  }
  x.c->r[17] |= x.c->r[2];
  x.ret(x.c->r[17]);
}
/** Build the full EU two-bit context mask, including all ID override families.
 * Accumulate decoded targets first, then reload the full unmasked card
 * halfword. Constant families replace the mask. Conditional families add to it.
 * Card4842 and unlisted IDs keep it; card6410 queries word+20 only outside
 * group2 and a nonzero result overrides with1. Calls/guest frame are native
 * side effects; neither purity nor a speculative relationship meaning is
 * declared. */
void buildContextSideMask(SwapCtx &x) {
  CallbackFrame<3> frame(x);
  x.c->r[18] = x.arg(0);
  collectTargetSides(x);
  const auto card = ctx::card(x, x.c->r[18]);
  x.c->r[2] = card;
  x.c->r[3] = card;
  if (contains(kOneIds, card)) {
    x.ret(1);
    return;
  }
  if (contains(kTwoIds, card)) {
    x.ret(2);
    return;
  }
  if (contains(kThreeIds, card)) {
    x.ret(3);
    return;
  }
  if (contains(kZeroIds, card)) {
    x.ret(0);
    return;
  }
  if (card == 6410) {
    x.c->r[3] = (ctx::sourceHigh(x, x.c->r[18]) >> 4) & 3u;
    x.c->r[2] = 2;
    if (x.c->r[3] != 2) {
      x.c->r[4] = x.at<uint32_t>(x.c->r[18] + 20);
      ctx::callAt(x, fn::QueryPayload, offsetOf(0x09F49A68));
      if (x.c->r[2]) {
        x.ret(1);
        return;
      }
    }
  } else if (card == 5766 || card == 4794 || contains(kGroupOneIds, card) ||
             contains(kGroupTwoIds, card)) {
    addConditionalSide(x, card);
    return;
  } else if (card != 4842)
    x.c->r[3] = 4108;
  x.ret(x.c->r[17]);
}
SwapReg reg({"libduel_eng.BuildContextSideMask", "libduel_eng",
             offsetOf(0x09F49388), buildContextSideMask});
} // namespace
