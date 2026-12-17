/* EU field-face toggle command consumer; native notifications remain external.
 */
#include "card_descriptor.h"
#include "native_call.h"
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t Publish = offsetOf(0x09F62D88);
constexpr uint32_t AwaitNotification = offsetOf(0x09F62DD0);
constexpr uint32_t WriteFieldBit = offsetOf(0x09F43844);
constexpr uint32_t CleanupField = offsetOf(0x09F44F30);
constexpr uint32_t AddSetupKey = offsetOf(0x09EB3E88);
} // namespace fn
constexpr uint32_t kPacket = 0x10D0C0, kBusy = 0x10D8CC, kPhase = 0x10D8D0,
                   kLastCard = 0x10C5C4, kVisibilitySerial = 0x111C5C,
                   kSide = 0x10C084;
constexpr uint32_t kBeginNotification = 71, kFaceNotification = 26,
                   kEndNotification = 67, kFaceChangedBit = 19, kNativeBit = 1,
                   kTouchedFlag = 0x80, kMonsterPositions = 5, kSetupKey = 28;
struct TogglePacket {
  uint16_t header, position, requestedFace, flags;
};
static_assert(sizeof(TogglePacket) == 8 && offsetof(TogglePacket, flags) == 6);
struct ToggleSaveArea {
  uint8_t unknown00[8];
  std::array<uint32_t, 8> savedS;
  uint32_t savedFp, savedRa;
  uint8_t unknown30[8];
  uint32_t skipLocalChange, requestedFace;
};
static_assert(sizeof(ToggleSaveArea) == 64 &&
              offsetof(ToggleSaveArea, savedRa) == 44 &&
              offsetof(ToggleSaveArea, skipLocalChange) == 56);
/** Own the exact 64-byte native frame. The two local words stay guest-backed
 * because notification callees can change them. Restore all saved registers
 * from guest bytes; do not assume their initially saved values stayed intact.
 */
class ToggleFrame {
  SwapCtx &x_;
  GuestStack stack_;

public:
  explicit ToggleFrame(SwapCtx &x) : x_(x), stack_(x, 64) {
    auto &s = data();
    s.savedRa = x.c->r[31];
    s.savedFp = x.c->r[30];
    for (unsigned j = 8; j > 0; --j)
      s.savedS[j - 1] = x.c->r[16 + j - 1];
  }
  ToggleFrame(const ToggleFrame &) = delete;
  ToggleFrame &operator=(const ToggleFrame &) = delete;
  ToggleSaveArea &data() { return x_.at<ToggleSaveArea>(stack_.addr()); }
  ~ToggleFrame() {
    auto &s = data();
    x_.c->r[31] = s.savedRa;
    x_.c->r[30] = s.savedFp;
    for (unsigned j = 8; j > 0; --j)
      x_.c->r[16 + j - 1] = s.savedS[j - 1];
  }
};
uint32_t upper(SwapCtx &x, uint32_t offset) {
  return ctx::upperAddress(x, offset);
}
void callAt(SwapCtx &x, uint32_t function, uint32_t returnAddress) {
  ctx::callAt(x, function, offsetOf(returnAddress));
}
void incrementPhase(SwapCtx &x) {
  x.c->r[4] = ctx::word(x, kPhase) + 1u;
  x.c->r[3] = upper(x, kPhase);
  x.at<uint32_t>(x.addr(kPhase)) = x.c->r[4];
}
void publish(SwapCtx &x, uint32_t code, uint32_t second, uint32_t third,
             uint32_t fourth, uint32_t returnAddress) {
  x.c->r[4] = code;
  x.c->r[5] = second;
  x.c->r[6] = third;
  x.c->r[7] = fourth;
  callAt(x, fn::Publish, returnAddress);
}
/** Phase1 waits for notification71, then publishes notification26. Saved packet
 * flags control whether to set field bit1 and whether to use the explicit face
 * argument or invert the fresh field halfword. Reads after the wait are fresh.
 * Notification publication preserves the original r2/r3 packed-word residues.
 */
void publishFaceChange(SwapCtx &x, ToggleFrame &frame) {
  if (x.c->r[16] || x.c->r[30]) {
    x.c->r[4] = x.c->r[20];
    x.c->r[5] = x.c->r[21];
    x.c->r[6] = x.c->r[7] = 1;
    callAt(x, fn::WriteFieldBit, 0x09F3CB78);
  }
  x.c->r[2] = frame.data().skipLocalChange;
  const auto coordinate = x.c->r[18] | ((x.c->r[21] & 31u) << 1);
  if (x.c->r[2]) {
    x.c->r[2] = frame.data().requestedFace & 1u;
    x.c->r[3] = (x.c->r[2] << 14) | coordinate;
    x.c->r[2] = x.at<FieldCardSlot>(x.c->r[17]).unknown06 & 1u;
    x.c->r[2] = (x.c->r[2] << 15) | x.c->r[3];
    publish(x, kFaceNotification, x.c->r[2] & 65535u, 1, 0, 0x09F3CBC4);
  } else {
    x.c->r[3] = coordinate;
    x.c->r[2] = x.c->r[30] != 0;
    x.c->r[6] = x.c->r[2] ^ 1u;
    const auto &slot = x.at<FieldCardSlot>(x.c->r[17]);
    x.c->r[4] = ((1u - slot.unknown08) & 1u) << 14;
    x.c->r[3] |= x.c->r[4];
    x.c->r[2] = ((slot.unknown06 & 1u) << 15) | x.c->r[3];
    publish(x, kFaceNotification, x.c->r[2] & 65535u, x.c->r[6], 0, 0x09F3CC14);
  }
  incrementPhase(x);
}
/** Toggle the native visibility halfword in phase2, unless saved flag8 skips
 * the local change. Covering invokes native cleanup; uncovering increments a
 * wrapping serial and stores its low half. Only raw positions below5 trigger
 * field-bit19 writes and the same-side cleanup counter. */
void applyFaceChange(SwapCtx &x, ToggleFrame &frame) {
  x.c->r[3] = frame.data().skipLocalChange;
  if (!x.c->r[3]) {
    auto &slot = x.at<FieldCardSlot>(x.c->r[17]);
    x.c->r[3] = slot.unknown08 == 0;
    slot.unknown08 = uint16_t(x.c->r[3]);
    if (slot.unknown08) {
      x.c->r[3] = upper(x, kVisibilitySerial);
      x.c->r[4] = ctx::word(x, kVisibilitySerial) + 1u;
      x.at<uint32_t>(x.addr(kVisibilitySerial)) = x.c->r[4];
      slot.unknown04 = uint16_t(x.c->r[4]);
    } else {
      x.c->r[4] = x.c->r[20];
      x.c->r[5] = x.c->r[21];
      callAt(x, fn::CleanupField, 0x09F3CC88);
      x.c->r[3] = ctx::word(x, kSide);
      x.c->r[1] = x.c->r[21] < kMonsterPositions;
      if (x.c->r[20] == x.c->r[3] && x.c->r[1]) {
        x.c->r[4] = kSetupKey;
        x.c->r[5] = 1;
        callAt(x, fn::AddSetupKey, 0x09F3CCB0);
      }
    }
    x.c->r[1] = x.c->r[21] < kMonsterPositions;
    if (x.c->r[1]) {
      x.c->r[4] = x.c->r[20];
      x.c->r[5] = x.c->r[21];
      x.c->r[6] = kFaceChangedBit;
      x.c->r[7] = x.at<FieldCardSlot>(x.c->r[17]).unknown08;
      callAt(x, fn::WriteFieldBit, 0x09F3CCD0);
    }
  }
  if (x.c->r[16])
    publish(x, kEndNotification, x.c->r[20], x.c->r[19], 1, 0x09F3CCEC);
  const auto stateAddress =
      x.addr(offsetOf(kFieldCardSlots) + 16) + x.c->r[23] + x.c->r[22];
  x.c->r[5] = stateAddress;
  x.c->r[4] = x.at<uint32_t>(stateAddress) | kTouchedFlag;
  x.c->r[3] = ctx::word(x, kPhase);
  x.at<uint32_t>(stateAddress) = x.c->r[4];
  x.c->r[4] = x.c->r[3] + 1u;
  x.c->r[3] = upper(x, kPhase);
  x.at<uint32_t>(x.addr(kPhase)) = x.c->r[4];
}
/** Consume the complete four-phase field-face packet. There is no fallthrough
 * between phases in a single invocation. Empty card clears busy regardless of
 * phase; unknown phase leaves it. Busy notification returns preserve all native
 * effects. Phase0 can publish twice; phase3 clears busy only after notification
 * completion. r2 is a native residue, not a synthesized completion Boolean. */
void consumeFieldFaceToggle(SwapCtx &x) {
  ToggleFrame frame(x);
  const auto packet = x.at<TogglePacket>(x.addr(kPacket));
  x.c->r[20] = (packet.header >> 15) & 1u;
  x.c->r[21] = packet.position;
  x.c->r[22] = x.c->r[21] * kFieldCardSlotStride;
  x.c->r[18] = x.c->r[20];
  x.c->hi = 0;
  x.c->lo = x.c->r[18] * kPlayerRecordStride;
  x.c->r[23] = x.c->lo;
  frame.data().requestedFace = packet.requestedFace;
  const auto field = descriptorPlayerRecord(x, x.c->r[18]) + 48 + x.c->r[22];
  x.c->r[17] = field;
  x.c->r[4] = x.at<FieldCardSlot>(field).cardIdAndFlags;
  x.c->r[5] = packet.flags & 1u;
  x.c->r[30] = packet.flags & 2u;
  x.c->r[16] = packet.flags & 4u;
  x.c->r[3] = packet.flags & 8u;
  frame.data().skipLocalChange = x.c->r[3];
  x.c->r[19] = x.c->r[4] & kDescriptorIdMask;
  if (!x.c->r[19]) {
    x.c->r[3] = upper(x, kBusy);
    x.at<uint32_t>(x.addr(kBusy)) = 0;
    return;
  }
  x.c->r[4] = ctx::word(x, kPhase);
  const auto phase = x.c->r[4];
  x.c->r[3] = phase == 3 ? 3 : phase == 2 ? 2 : 1;
  if (phase == 0) {
    if (x.c->r[5]) {
      x.c->r[2] = upper(x, kLastCard);
      x.at<uint32_t>(x.addr(kLastCard)) = x.c->r[19];
      publish(x, kBeginNotification, x.c->r[20], x.c->r[19], 0, 0x09F3CB10);
    }
    if (x.c->r[16])
      publish(x, kBeginNotification, x.c->r[20], x.c->r[19], 1, 0x09F3CB2C);
    incrementPhase(x);
    return;
  }
  if (phase > 3)
    return;
  x.c->r[4] = phase == 1   ? kBeginNotification
              : phase == 2 ? kFaceNotification
                           : kEndNotification;
  callAt(x, fn::AwaitNotification,
         phase == 1   ? 0x09F3CB4C
         : phase == 2 ? 0x09F3CC34
                      : 0x09F3CD28);
  if (x.c->r[2])
    return;
  if (phase == 1)
    publishFaceChange(x, frame);
  else if (phase == 2)
    applyFaceChange(x, frame);
  else {
    x.c->r[3] = upper(x, kBusy);
    x.at<uint32_t>(x.addr(kBusy)) = 0;
  }
}
SwapReg reg({"libduel_eng.ConsumeFieldFaceToggleCommand", "libduel_eng",
             offsetOf(0x09F3C9FC), consumeFieldFaceToggle});
} // namespace
