/* EU command29: reorder a physical source and publish its reference metadata.
 */
#include "card_descriptor.h"
#include "native_call.h"
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t FindGraveyard = offsetOf(0x09F4A7A0);
constexpr uint32_t FindBanished = offsetOf(0x09F4A814);
constexpr uint32_t FindHand = offsetOf(0x09F4A888);
constexpr uint32_t RotateGraveyard = offsetOf(0x09F549C0);
constexpr uint32_t RotateBanished = offsetOf(0x09F54AB4);
constexpr uint32_t Publish = offsetOf(0x09F62D88);
constexpr uint32_t Wait = offsetOf(0x09F62DD0);
} // namespace fn
constexpr uint32_t kPacket = 0x10D0C0, kPhase = 0x10D8D0, kBusy = 0x10D8CC;
constexpr uint32_t kRingCursor = 0x10CE74, kRingEntries = 0x10CE78;
constexpr uint32_t kMetadataByteOffset = 0x1F6D;
constexpr uint32_t kHand = 11, kDeck = 13, kGraveyard = 14, kBanished = 15;
constexpr uint32_t kReorderNotice = 22, kReferenceNotice = 23, kRingRank = 6;
struct ReorderPacket {
  uint16_t header, zone, key, rank;
};
struct ReorderSaveArea {
  uint8_t unknown00[12];
  std::array<uint32_t, 4> savedS;
  uint32_t savedRa;
  uint8_t unknown20[12];
  uint16_t packedReference, unknown2E;
};
static_assert(sizeof(ReorderPacket) == 8 && offsetof(ReorderPacket, rank) == 6);
static_assert(sizeof(ReorderSaveArea) == 48 &&
              offsetof(ReorderSaveArea, savedS) == 12 &&
              offsetof(ReorderSaveArea, savedRa) == 28 &&
              offsetof(ReorderSaveArea, packedReference) == 44);
/** Preserve the native 48-byte frame, including a partially initialized local
 * reference halfword. Unused bytes remain guest data rather than host zeros. */
class ReorderFrame {
  SwapCtx &x_;
  GuestStack stack_;

public:
  explicit ReorderFrame(SwapCtx &x) : x_(x), stack_(x, 48) {
    data().savedRa = x.c->r[31];
    for (unsigned j = 4; j > 0; --j)
      data().savedS[j - 1] = x.c->r[16 + j - 1];
  }
  ReorderFrame(const ReorderFrame &) = delete;
  ReorderFrame &operator=(const ReorderFrame &) = delete;
  ReorderSaveArea &data() { return x_.at<ReorderSaveArea>(stack_.addr()); }
  uint32_t packedAddress() const { return stack_.addr() + 44; }
  ~ReorderFrame() {
    x_.c->r[31] = data().savedRa;
    for (unsigned j = 4; j > 0; --j)
      x_.c->r[16 + j - 1] = data().savedS[j - 1];
  }
};
void incrementPhase(SwapCtx &x) {
  x.c->r[4] = ctx::word(x, kPhase) + 1u;
  x.c->r[3] = ctx::upperAddress(x, kPhase);
  x.at<uint32_t>(x.addr(kPhase)) = x.c->r[4];
}
/** Check a counted zone before rotating it. Lookup uses a full key word and
 * compares against count-1 saved before the call; a miss may still notify.
 * Do not turn this check into validity rejection or compare a fresh count. */
void reorderCountedSource(SwapCtx &x, bool banished) {
  const auto storage = banished ? kBanishedStorage : kGraveyardStorage;
  const auto owner = x.c->r[17];
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  x.c->r[4] = owner;
  x.c->r[5] = x.c->r[18];
  x.c->r[3] = x.c->lo;
  x.c->r[2] = zoneCount(x, descriptorPlayerRecord(x, owner), storage);
  x.c->r[16] = x.c->r[2] - 1u;
  ctx::callAt(x, banished ? fn::FindBanished : fn::FindGraveyard,
              offsetOf(banished ? 0x09F3D68C : 0x09F3D628));
  if (x.c->r[16] == x.c->r[2])
    return;
  x.c->r[4] = x.c->r[17];
  x.c->r[5] = x.c->r[18] & 65535u;
  ctx::callAt(x, banished ? fn::RotateBanished : fn::RotateGraveyard,
              offsetOf(banished ? 0x09F3D6A0 : 0x09F3D63C));
  x.c->r[4] = kReorderNotice;
  x.c->r[5] = x.c->r[17];
  x.c->r[6] = x.c->r[19];
  x.c->r[7] = x.c->r[18];
  ctx::callAt(x, fn::Publish, offsetOf(banished ? 0x09F3D6B4 : 0x09F3D650));
}
/** Append a packed reference at the current raw ring cursor, then wrap the
 * freshly reloaded cursor modulo128. Owner1/zone4/key9 fill bits0..13.
 * Bits14..15 come from metadata bits5..6 indexed by key, independently of
 * packet owner. Keep the original byte/halfword stores in the local guest
 * frame. */
void appendReference(SwapCtx &x, ReorderFrame &frame) {
  const auto address = frame.packedAddress();
  auto &low = x.at<uint8_t>(address);
  low = uint8_t((low & ~1u) | (x.c->r[17] & 1u));
  low = uint8_t((low & ~30u) | ((x.c->r[19] & 15u) << 1));
  frame.data().packedReference = uint16_t(
      (frame.data().packedReference & ~0x3FE0u) | ((x.c->r[18] & 511u) << 5));
  const auto key = (frame.data().packedReference >> 5) & 511u;
  const auto metadata = x.at<uint8_t>(descriptorPlayerRecord(x, 0) +
                                      kMetadataByteOffset + key * 4);
  auto &high = x.at<uint8_t>(address + 1);
  high = uint8_t((high & 63u) | (((metadata >> 5) & 3u) << 6));
  const auto cursor = ctx::word(x, kRingCursor);
  x.c->r[4] = cursor << 1;
  x.c->r[5] = frame.data().packedReference;
  x.at<uint16_t>(x.addr(kRingEntries) + x.c->r[4]) = uint16_t(x.c->r[5]);
  x.c->r[3] = (ctx::word(x, kRingCursor) + 1u) & 127u;
  x.at<uint32_t>(x.addr(kRingCursor)) = x.c->r[3];
}
/** Execute all three native phases without fallthrough. Packet scalars are
 * saved once per invocation. Phase0 optionally rotates GY/banished and
 * advances; phase1 waits, optionally records metadata, queries Hand index only
 * for zone11, publishes the packed index/zone and advances. Phase2 waits then
 * clears busy. Unknown phases retain incoming r2 and all non-frame memory. A
 * missing source does not stop phase advancement; notification results remain
 * native residues. */
void consumeSourceReorder(SwapCtx &x) {
  ReorderFrame frame(x);
  const auto packet = x.at<ReorderPacket>(x.addr(kPacket));
  x.c->r[17] = (packet.header >> 15) & 1u;
  x.c->r[19] = packet.zone;
  x.c->r[18] = packet.key;
  x.c->r[16] = packet.rank;
  const auto phase = ctx::word(x, kPhase);
  x.c->r[4] = phase;
  x.c->r[3] = phase == 2 ? 2 : 1;
  if (!phase) {
    x.c->r[3] = kGraveyard;
    if (x.c->r[19] == kGraveyard)
      reorderCountedSource(x, false);
    x.c->r[3] = kBanished;
    if (x.c->r[19] == kBanished)
      reorderCountedSource(x, true);
    incrementPhase(x);
    return;
  }
  if (phase != 1 && phase != 2)
    return;
  x.c->r[4] = phase == 1 ? kReorderNotice : kReferenceNotice;
  ctx::callAt(x, fn::Wait, offsetOf(phase == 1 ? 0x09F3D6D4 : 0x09F3D810));
  if (x.c->r[2])
    return;
  if (phase == 2) {
    x.c->r[3] = ctx::upperAddress(x, kBusy);
    x.at<uint32_t>(x.addr(kBusy)) = 0;
    return;
  }
  if (x.c->r[16] >= kRingRank)
    appendReference(x, frame);
  x.c->r[2] = kHand;
  if (x.c->r[19] == kHand) {
    x.c->r[4] = x.c->r[17];
    x.c->r[5] = x.c->r[18];
    ctx::callAt(x, fn::FindHand, offsetOf(0x09F3D7C8));
  } else
    x.c->r[2] = 0;
  x.c->r[2] = (x.c->r[19] & 255u) | ((x.c->r[2] & 255u) << 8);
  x.c->r[3] = x.c->r[19] ^ kDeck;
  x.c->r[4] = kReferenceNotice;
  x.c->r[5] = x.c->r[17];
  x.c->r[6] = x.c->r[2] & 65535u;
  x.c->r[7] = x.c->r[3] == 0;
  ctx::callAt(x, fn::Publish, offsetOf(0x09F3D7F0));
  incrementPhase(x);
}
SwapReg reg({"libduel_eng.ConsumeSourceReorderCommand29", "libduel_eng",
             offsetOf(0x09F3D580), consumeSourceReorder});
} // namespace
