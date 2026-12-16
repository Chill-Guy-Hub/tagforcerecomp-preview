/* EU phased Banished procedure. Queued movement remains engine-owned. */
#include "callback_frame.h"
#include "card_descriptor.h"
#include "next_callbacks.h"
#include "player_gates.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace players = duel_eng::player_gates;
namespace banished_fn {
constexpr uint32_t BeginBatch = offsetOf(0x09F2C0C4);
constexpr uint32_t MovePhysical = offsetOf(0x09F2F9B0);
constexpr uint32_t ShuffleDeck = offsetOf(0x09F2BDF8);
constexpr uint32_t EndBatch = offsetOf(0x09F2C210);
} // namespace banished_fn
enum class BanishedPhase : uint32_t {
  AdvanceSide = 125,
  MoveLast = 126,
  VisitSide = 127,
  Begin = 128
};
struct BanishedPhaseState {
  uint32_t phase, side;
};
static_assert(sizeof(BanishedPhaseState) == 8 &&
              offsetof(BanishedPhaseState, side) == 4);
constexpr uint32_t kPhaseState = 0x10CF88;
uint32_t countForSide(SwapCtx &x, uint32_t owner) {
  return players::record(x, owner).unknown1C;
}
/** Execute exactly one native continuation step. Begin opens a batch;
 * visit skips empty Banished piles without shuffling; move emits the final
 * descriptor's physical key, or shuffles once the pile is empty. Advancing
 * the side closes after the second visit. No private retry loop applies
 * queued moves: reentering MoveLast before engine completion repeats a key.
 * Preserve native phase-valued results, including the empty VisitSide=125
 * result, guest frame/return sites, integer scratch and multiply residues. */
void advanceBanishedReturnPhase(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  auto &state = x.at<BanishedPhaseState>(x.addr(kPhaseState));
  const auto side = state.side;
  x.c->r[4] = ctx::word(x, ctx::kTurnPlayer) ^ side;
  x.c->r[5] = state.phase;
  const auto phase = static_cast<BanishedPhase>(state.phase);
  if (phase == BanishedPhase::Begin) {
    x.c->r[3] = uint32_t(BanishedPhase::VisitSide);
    x.ret((x.addr(kPhaseState + offsetof(BanishedPhaseState, side)) + 0x8000u) &
          0xFFFF0000u);
    state.side = 0;
    x.c->r[31] = x.addr(offsetOf(0x09F5E944));
    ctx::call(x, banished_fn::BeginBatch);
    return x.ret(uint32_t(BanishedPhase::VisitSide));
  }
  if (phase == BanishedPhase::AdvanceSide) {
    const auto next = side + 1u;
    x.c->r[3] = next;
    x.ret((x.addr(kPhaseState + offsetof(BanishedPhaseState, side)) + 0x8000u) &
          0xFFFF0000u);
    x.c->r[1] = ctx::signedValue(next) < 2;
    state.side = next;
    if (x.c->r[1])
      return x.ret(uint32_t(BanishedPhase::VisitSide));
    x.c->r[31] = x.addr(offsetOf(0x09F5EA18));
    ctx::call(x, banished_fn::EndBatch);
    return x.ret(0);
  }
  if (phase != BanishedPhase::VisitSide && phase != BanishedPhase::MoveLast) {
    x.c->r[3] = uint32_t(BanishedPhase::VisitSide);
    return x.ret(0);
  }
  const auto owner = x.c->r[4] & 1u;
  if (phase == BanishedPhase::VisitSide) {
    x.c->r[5] = owner;
    x.c->hi = 0;
    x.c->lo = owner * kPlayerRecordStride;
    x.c->r[5] = x.c->lo;
    x.c->r[3] = countForSide(x, owner);
    if (!x.c->r[3])
      return x.ret(uint32_t(BanishedPhase::AdvanceSide));
  }
  x.c->r[3] = owner;
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  x.c->r[5] = x.c->lo;
  const auto count = countForSide(x, owner);
  x.ret(count);
  if (!count) {
    x.c->r[31] = x.addr(offsetOf(0x09F5E9EC));
    ctx::call(x, banished_fn::ShuffleDeck);
    return x.ret(uint32_t(BanishedPhase::AdvanceSide));
  }
  const auto record = descriptorPlayerRecord(x, owner);
  const auto address = descriptorAddress(record, kBanishedStorage, count - 1u);
  const auto &last = x.at<DuelCardUidEntry>(address);
  const uint32_t low = (last.uidLowSource >> 5) & 1u;
  const uint32_t high = (last.uidHighSource >> 6) & 255u;
  x.c->r[3] = low;
  x.ret(high << 1);
  x.c->r[31] = x.addr(offsetOf(0x09F5E9DC));
  ctx::pair(x, banished_fn::MovePhysical, x.c->r[4], low + x.c->r[2]);
  x.ret(uint32_t(BanishedPhase::MoveLast));
}
SwapReg reg({"libduel_eng.AdvanceBanishedReturnPhase", "libduel_eng",
             offsetOf(0x09F5E8E4), advanceBanishedReturnPhase});
} // namespace
