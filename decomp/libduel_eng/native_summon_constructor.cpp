/* EU native summon action constructor. Submission/legality remain engine-owned.
 */
#include "card_descriptor.h"
#include "native_call.h"
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t FindSlot = offsetOf(0x09F4E500);
constexpr uint32_t HasCard4957 = offsetOf(0x09F4C704);
constexpr uint32_t LocateKey = descriptor_fn::LocatePhysicalKey;
constexpr uint32_t Submit = offsetOf(0x09E8CBDC);
} // namespace fn
struct ConstructorSavedState {
  uint8_t unknown00[4];
  std::array<uint32_t, 6> savedS;
  uint32_t savedRa;
};
static_assert(sizeof(ConstructorSavedState) == 32 &&
              offsetof(ConstructorSavedState, savedS) == 4 &&
              offsetof(ConstructorSavedState, savedRa) == 28);
class ConstructorFrame {
  SwapCtx &x_;
  GuestStack stack_;

public:
  explicit ConstructorFrame(SwapCtx &x) : x_(x), stack_(x, 32) {
    saved().savedRa = x.c->r[31];
    for (unsigned j = 6; j > 0; --j)
      saved().savedS[j - 1] = x.c->r[16 + j - 1];
  }
  ConstructorFrame(const ConstructorFrame &) = delete;
  ConstructorFrame &operator=(const ConstructorFrame &) = delete;
  ConstructorSavedState &saved() {
    return x_.at<ConstructorSavedState>(stack_.addr());
  }
  ~ConstructorFrame() {
    x_.c->r[31] = saved().savedRa;
    for (unsigned j = 6; j > 0; --j)
      x_.c->r[16 + j - 1] = saved().savedS[j - 1];
  }
};
struct NativeSummonAction {
  uint8_t header, unknown01[3];
  uint16_t flagsLow, flagsHigh;
  uint8_t targetCount, unknown09, unknown0A[13], unknown17, unknown18[4];
};
struct ActionHeaderHalfwords {
  uint16_t low, high;
};
static_assert(sizeof(NativeSummonAction) == 28 &&
              offsetof(NativeSummonAction, flagsLow) == 4 &&
              offsetof(NativeSummonAction, flagsHigh) == 6 &&
              offsetof(NativeSummonAction, targetCount) == 8 &&
              offsetof(NativeSummonAction, unknown17) == 23);
static_assert(sizeof(ActionHeaderHalfwords) == 4 &&
              offsetof(ActionHeaderHalfwords, high) == 2);
constexpr uint32_t kAction = 0x10D0A4;
constexpr uint32_t kOwnerMask = 1, kSlotMask = 0x1E, kFaceMask = 0x20,
                   kPolicyMask = 0xC0;
constexpr uint32_t kCardWordPreserveMask = 0xFF8000FF,
                   kKeyHalfPreserveMask = 0x7F;
constexpr uint32_t kConstructorLow3Value = 3, kRequiredFlag = 4, kGraveyardFlag = 0x20;
constexpr uint32_t kGraveyardPosition = 14, kFaceOverrideCard = 4957;
/** Build only the native fields owned by this constructor, in source order.
 * Retain byte/word/halfword stores and residual header states at the lookup
 * boundary. Read source ID after header/byte clears, and source physical key
 * after the card-word store. Do not copy the input descriptor in advance: a
 * readable overlapping guest source must observe those earlier writes. */
void buildActionRecord(SwapCtx &x) {
  auto &action = x.at<NativeSummonAction>(x.addr(kAction));
  const uint32_t oldHeader = action.header;
  const auto ownerHeader = (oldHeader & ~kOwnerMask) | (x.c->r[21] & 1u);
  action.header = uint8_t(ownerHeader);
  const auto slotHeader =
      (ownerHeader & ~kSlotMask) | ((x.c->r[20] & 15u) << 1);
  action.header = uint8_t(slotHeader);
  const auto faceHeader = (slotHeader & ~kFaceMask) | ((x.c->r[18] & 1u) << 5);
  action.header = uint8_t(faceHeader);
  action.header =
      uint8_t((faceHeader & ~kPolicyMask) | ((x.c->r[17] & 3u) << 6));
  x.c->r[8] = oldHeader;
  x.c->r[7] = ownerHeader;
  x.c->r[6] = slotHeader;
  x.c->r[5] = faceHeader;
  action.unknown09 = 0;
  action.targetCount = 0;
  const auto card = x.at<uint16_t>(x.c->r[19]) & kDescriptorIdMask;
  auto &word = x.at<uint32_t>(x.addr(kAction));
  word = (word & kCardWordPreserveMask) | (card << 8);
  const auto key = descriptorPhysicalKey(x, x.c->r[19]);
  auto &keyHalf = x.at<ActionHeaderHalfwords>(x.addr(kAction)).high;
  keyHalf = uint16_t((keyHalf & kKeyHalfPreserveMask) | ((key & 511u) << 7));
  action.unknown17 = uint8_t((action.unknown17 & ~7u) | kConstructorLow3Value);
  action.flagsLow = uint16_t(x.c->r[16] | kRequiredFlag);
  action.flagsHigh = uint16_t(x.c->r[16] >> 16);
  x.c->r[3] = x.c->r[16] >> 16;
  x.ret(uint32_t(keyHalf) << 16);
  x.c->r[4] = keyHalf >> 7;
}
/** Construct and submit one native action using player/source/face/policy/flags
 * in r4..r8. Save all five inputs before native slot lookup. A signed-negative
 * slot returns immediately without modifying the action record. Otherwise a
 * nonzero HasCard4957 query forces face bit one; input words retain native
 * truncation into owner1/slot4/face1/policy2, card13 and physical9 fields.
 * Locate the physical key after record construction. Position14 adds flag20;
 * neither miss1000 nor battle fallback is rejected here. Forward submission
 * with residual arguments and return its native result, without inventing
 * legality, movement completion, method provenance or acknowledgements. */
void buildNativeSummonAction(SwapCtx &x) {
  ConstructorFrame frame(x);
  x.c->r[19] = x.arg(1);
  x.c->r[18] = x.arg(2);
  x.c->r[17] = x.arg(3);
  x.c->r[16] = x.arg(4);
  x.c->r[21] = x.arg(0);
  ctx::callAt(x, fn::FindSlot, offsetOf(0x09E8D210));
  x.c->r[20] = x.c->r[2];
  if (ctx::signedValue(x.c->r[20]) < 0)
    return;
  x.c->r[4] = kFaceOverrideCard;
  ctx::callAt(x, fn::HasCard4957, offsetOf(0x09E8D224));
  if (x.c->r[2])
    x.c->r[18] = 1;
  buildActionRecord(x);
  ctx::callAt(x, fn::LocateKey, offsetOf(0x09E8D390));
  x.c->r[3] = (x.c->r[2] >> 8) & 255u;
  x.ret(kGraveyardPosition);
  if (x.c->r[3] == kGraveyardPosition) {
    auto &flags = x.at<NativeSummonAction>(x.addr(kAction)).flagsLow;
    x.c->r[3] = flags | kGraveyardFlag;
    flags = uint16_t(x.c->r[3]);
    x.ret(
        ctx::upperAddress(x, kAction + offsetof(NativeSummonAction, flagsLow)));
  }
  ctx::callAt(x, fn::Submit, offsetOf(0x09E8D3C0));
}
SwapReg reg({"libduel_eng.BuildNativeSummonAction", "libduel_eng",
             offsetOf(0x09E8D1D8), buildNativeSummonAction});
} // namespace
