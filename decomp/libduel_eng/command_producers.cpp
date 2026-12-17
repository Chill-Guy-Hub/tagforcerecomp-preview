/* EU command producers: exact wire packing and native gate ordering.
 * Protocol numbers deliberately carry no unverified gameplay interpretation. */
#include "callback_frame.h"
#include "duel_data.h"
#include "native_call.h"
#include <initializer_list>

namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t Enqueue = offsetOf(0x09F38F00);
constexpr uint32_t ReadPlayerBit1 = offsetOf(0x09F55CDC);
constexpr uint32_t QueryEA504 = offsetOf(0x09F55D04);
constexpr uint32_t SetSlotBit = offsetOf(0x09F43844);
constexpr uint32_t QueryE7FD8 = offsetOf(0x09F537D8);
constexpr uint32_t HasSourceLink = offsetOf(0x09F459DC);
constexpr uint32_t HasEffect = offsetOf(0x09F465C0);
constexpr uint32_t HasEffectKind = offsetOf(0x09F4679C);
constexpr uint32_t FindEffect = offsetOf(0x09F46678);
} // namespace fn

enum class Command : uint16_t {
  Protocol25 = 0x25,
  SetSlotBit = 0x2A,
  Protocol30 = 0x30,
  Protocol36 = 0x36,
  Protocol37 = 0x37,
  Protocol38 = 0x38,
  SetPlayerBit1 = 0x52,
  Protocol3B = 0x3B,
  Protocol3F = 0x3F,
  Protocol57 = 0x57,
  Protocol5A = 0x5A
};
constexpr uint32_t kOwnerFlag = 0x8000, kHalfMask = 0xFFFF;
constexpr uint32_t kKind1 = 0x100, kSourceKind = 0xA00;

/** Form the wire header from the full owner word: any nonzero value sets bit15.
 * This differs from the low-bit owner used to index player records. */
uint32_t header(Command command, uint32_t owner) {
  return static_cast<uint32_t>(command) | (owner ? kOwnerFlag : 0);
}

/** Publish native callee-saved argument copies at their actual register ABI.
 * The owning CallbackFrame restores their incoming values on every exit. */
void savedArguments(SwapCtx &x, std::initializer_list<uint32_t> values) {
  unsigned reg = 16;
  for (uint32_t value : values)
    x.c->r[reg++] = value;
}

/** Enter one original callee with the exact relocated return site and residual
 * registers; x.callLocal's default arguments must not zero live registers. */
void invoke(SwapCtx &x, uint32_t function, uint32_t returnSite) {
  ctx::callAt(x, function, offsetOf(returnSite));
}

/** Submit four already packed words; the original queue owns its return value,
 * suppression/capacity decisions and register side effects. */
void enqueue(SwapCtx &x, uint32_t returnSite, uint32_t code, uint32_t first,
             uint32_t second, uint32_t third) {
  x.c->r[4] = code;
  x.c->r[5] = first;
  x.c->r[6] = second;
  x.c->r[7] = third;
  invoke(x, fn::Enqueue, returnSite);
}

/** Queue protocol30. A signed-negative owner uses the separate unowned form
 * (code30, second=1) and preserves incoming r2; nonnegative owners use the
 * bit15 header form, seed r2 with that header, and pass second=0. */
void queueCommand30WithSignedOwner(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const uint32_t owner = x.arg(0), value = x.arg(1) & kHalfMask;
  if (static_cast<int32_t>(owner) < 0) {
    enqueue(x, 0x09F28A30, static_cast<uint32_t>(Command::Protocol30), value, 1,
            0);
  } else {
    const uint32_t code = header(Command::Protocol30, owner);
    x.ret(code);
    enqueue(x, 0x09F28A5C, code, value, 0, 0);
  }
}

/** Shared protocol25 producer for the two real mode2/mode3 entrypoints. Zero
 * amount is an exact no-op preserving r2. Signed values >=65536 saturate;
 * negatives remain signed-small and are truncated, rather than clamped. */
void queueCommand25(SwapCtx &x, uint32_t mode, uint32_t returnSite) {
  CallbackFrame<0> frame(x);
  uint32_t amount = x.arg(1);
  if (!amount)
    return;
  x.c->r[1] = static_cast<int32_t>(amount) < 65536;
  if (!x.c->r[1])
    amount = kHalfMask;
  const uint32_t code = header(Command::Protocol25, x.arg(0));
  x.ret(code);
  enqueue(x, returnSite, code, amount & kHalfMask, mode, 0);
}

/** Emit the mode2 variant, retaining its original native return site. */
void queueCommand25Mode2(SwapCtx &x) { queueCommand25(x, 2, 0x09F28B2C); }
/** Emit the mode3 variant, retaining its distinct native return site. */
void queueCommand25Mode3(SwapCtx &x) { queueCommand25(x, 3, 0x09F28B7C); }

/** Resolve a zero request through QueryEA504, then compare its full word with
 * the freshly queried player-state bit1. Equality retains the getter result;
 * inequality emits protocol52 with only the request's low halfword. Neither
 * query is cached or replaced by speculative card-effect semantics. */
void queuePlayerStateBit1Change(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  const uint32_t owner = x.arg(0);
  uint32_t requested = x.arg(1);
  savedArguments(x, {requested, owner});
  if (!requested) {
    invoke(x, fn::QueryEA504, 0x09F2BD4C);
    requested = x.c->r[16] = x.c->r[2];
  }
  x.c->r[4] = owner;
  invoke(x, fn::ReadPlayerBit1, 0x09F2BD58);
  if (requested == x.c->r[2])
    return;
  const uint32_t code = header(Command::SetPlayerBit1, owner);
  x.ret(code);
  enqueue(x, 0x09F2BD84, code, requested & kHalfMask, 0, 0);
}

/** Change a field-slot bit locally before queuing protocol2A. Read owner&1,
 * raw wrapping slot index and shift&31; compare the extracted bit with the
 * FULL requested word. Equal requests preserve incoming r2 and perform no
 * calls. The setter gets the original arguments, including nonboolean values;
 * the queue instead receives halfword-truncated slot/shift/request values. */
void queueFieldSlotBitChange(SwapCtx &x) {
  CallbackFrame<4, 32> frame(x);
  const uint32_t owner = x.arg(0), slot = x.arg(1), bit = x.arg(2),
                 requested = x.arg(3);
  savedArguments(x, {requested, bit, slot, owner});
  const uint32_t ownerBytes = (owner & 1u) * kPlayerRecordStride;
  const uint32_t flagsBase = x.moved(kFieldCardSlots, kModuleBase) + ownerBytes;
  x.c->hi = 0;
  x.c->lo = ownerBytes;
  x.c->r[8] = flagsBase + offsetof(FieldCardSlot, stateFlags);
  x.c->r[9] = ownerBytes;
  x.c->r[3] = (x.at<FieldCardSlot>(flagsBase + slot * kFieldCardSlotStride)
                   .stateFlags >>
               (bit & 31u)) &
              1u;
  if (requested == x.c->r[3])
    return;
  invoke(x, fn::SetSlotBit, 0x09F2C3F8);
  const uint32_t code = header(Command::SetSlotBit, owner);
  x.ret(code);
  enqueue(x, 0x09F2C41C, code, slot & kHalfMask, bit & kHalfMask,
          requested & kHalfMask);
}

/** Query the original six-register gate before protocol36. Nonzero rejects
 * with r2=0; zero packs arg2/arg4 as low/high bytes, uses arg1 as owner and
 * forwards arg3/arg5 FULL width. All six inputs survive gate clobbers via the
 * actual saved registers. Successful submission returns1 even if queue skips.
 */
void queueCommand36UnlessPredicate(SwapCtx &x) {
  CallbackFrame<5, 32> frame(x);
  const uint32_t owner = x.arg(1), low = x.arg(2), second = x.arg(3),
                 high = x.arg(4), third = x.arg(5);
  savedArguments(x, {third, second, high, low, owner});
  invoke(x, fn::QueryE7FD8, 0x09F2CD18);
  if (x.c->r[2]) {
    x.ret(0);
    return;
  }
  const uint32_t code = header(Command::Protocol36, owner);
  x.c->r[3] = low & 0xFF;
  x.ret((high & 0xFF) * 256u | x.c->r[3]);
  enqueue(x, 0x09F2CD5C, code, x.c->r[2], second, third);
  x.ret(1);
}

/** Queue protocol37 kind10 only for a matching native source-link predicate.
 * Predicate inputs split arg2's low halfword into two bytes; the subsequent
 * packet restores its original halfword and truncates arg3. No false-path
 * normalization or invented source/target owner masking is introduced. */
void queueCommand37ForSource(SwapCtx &x) {
  CallbackFrame<4, 32> frame(x);
  const uint32_t owner = x.arg(0), slot = x.arg(1), packed = x.arg(2),
                 value = x.arg(3);
  savedArguments(x, {value, packed, slot, owner});
  x.ret(packed & kHalfMask);
  x.c->r[6] = packed & 0xFF;
  x.c->r[7] = (packed >> 8) & 0xFF;
  invoke(x, fn::HasSourceLink, 0x09F2CDFC);
  if (!x.c->r[2])
    return;
  const uint32_t code = header(Command::Protocol37, owner);
  x.ret((slot & 0xFF) | kSourceKind);
  enqueue(x, 0x09F2CE30, code, x.c->r[2], packed & kHalfMask,
          value & kHalfMask);
}

/** Queue protocol37 kind1 only when HasEffect accepts the original owner,
 * slot and full effect code. Packet fields truncate slot to8 bits and effect/
 * value to16 bits; return and residual registers belong to the native callee.
 */
void queueCommand37ForEffect(SwapCtx &x) {
  CallbackFrame<4, 32> frame(x);
  const uint32_t owner = x.arg(0), slot = x.arg(1), effect = x.arg(2),
                 value = x.arg(3);
  savedArguments(x, {value, effect, slot, owner});
  invoke(x, fn::HasEffect, 0x09F2CEF4);
  if (!x.c->r[2])
    return;
  const uint32_t code = header(Command::Protocol37, owner);
  x.ret((slot & 0xFF) | kKind1);
  enqueue(x, 0x09F2CF28, code, x.c->r[2], effect & kHalfMask,
          value & kHalfMask);
}

/** Queue protocol37 after the exact-kind predicate accepts. The packet packs
 * low8(slot) and low8(kind), passes low16(effect), and adds bit8 to low8(arg4)
 * in the last word. The fifth argument is saved before the predicate. */
void queueCommand37ForEffectKind(SwapCtx &x) {
  CallbackFrame<5, 32> frame(x);
  const uint32_t owner = x.arg(0), slot = x.arg(1), effect = x.arg(2),
                 kind = x.arg(3), value = x.arg(4);
  savedArguments(x, {value, effect, kind, slot, owner});
  invoke(x, fn::HasEffectKind, 0x09F2CF78);
  if (!x.c->r[2])
    return;
  const uint32_t code = header(Command::Protocol37, owner);
  x.c->r[3] = slot & 0xFF;
  const uint32_t packed = x.c->r[3] | (kind & 0xFF) * 256u;
  x.ret((value & 0xFF) | kKind1);
  enqueue(x, 0x09F2CFBC, code, packed, effect & kHalfMask, x.c->r[2]);
}

/** Queue protocol38 for a nonzero native effect-list result. The packet stores
 * the returned index's low byte above the original slot's low byte, including
 * a zero low byte from a nonzero index256. False returns remain untouched. */
void queueCommand38ForMatchingEffect(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  const uint32_t owner = x.arg(0), slot = x.arg(1);
  savedArguments(x, {slot, owner});
  invoke(x, fn::FindEffect, 0x09F2CFF8);
  if (!x.c->r[2])
    return;
  const uint32_t code = header(Command::Protocol38, owner);
  const uint32_t packed = (slot & 0xFF) | (x.c->r[2] & 0xFF) * 256u;
  x.c->r[3] = slot & 0xFF;
  x.ret(packed);
  enqueue(x, 0x09F2D034, code, packed, 0, 0);
}

namespace step_fn {
constexpr uint32_t FinishPhase = offsetOf(0x09F2BDF8);
constexpr uint32_t LookupOrdinal = offsetOf(0x09EB3020);
constexpr uint32_t ResolveCoordinate = offsetOf(0x09F42E1C);
constexpr uint32_t Notify = offsetOf(0x09F15694);
constexpr uint32_t FindZoneF = offsetOf(0x09F4A814);
constexpr uint32_t QueryFC1C8 = 0xFC1C8, QueryFC1F0 = 0xFC1F0;
constexpr uint32_t EffectiveId = offsetOf(0x09F4ABF0);
constexpr uint32_t SlotUnknown0C = offsetOf(0x09F4A9D4);
constexpr uint32_t LocateSourceLink = offsetOf(0x09F45B50);
} // namespace step_fn
constexpr uint32_t kStepPhase = 0x10CF88, kUnknownCount111CB4 = 0x111CB4;
constexpr uint32_t kPhysicalMetadata = 0x110458, kPhysicalIdMask = 0x1FFF;
constexpr uint32_t kSpecialSlotCard = 5292, kNoSourceLink = 0xFFFF;
constexpr uint32_t kPhaseFinish = 126, kPhaseSubmit = 127, kPhaseInitial = 128;
constexpr uint32_t kCoordinate11 = 11, kCoordinate11PacketBits = 0x16;
constexpr uint32_t kZoneFPacketBits = 0x1E, kDestinationPacketBits = 0x1A;
constexpr uint32_t kFalseFlagBit = 0x40, kPackedKeyMask = 0x3FF;
constexpr uint32_t kPackedKeyShift = 6, kCommand3FNotification = 36;
constexpr uint32_t kPropertyTrueCoordinate = 12, kPropertyFalseCoordinate = 13;
constexpr uint32_t kOrdinalPacketParameter = 13;
struct PackedDescriptor {
  uint8_t unknown00, flags;
  uint16_t serialAndFlags;
};
struct SlotHalfword0C {
  uint8_t unknown00[12];
  uint16_t unknown0C;
};
static_assert(sizeof(PackedDescriptor) == 4 &&
              offsetof(PackedDescriptor, serialAndFlags) == 2);
static_assert(sizeof(SlotHalfword0C) == 14 &&
              offsetof(SlotHalfword0C, unknown0C) == 12);

/** Read the physical key's low bit from the descriptor flags. Higher card-id,
 * serial and flag bits in the same bytes must not leak into the key. */
uint32_t descriptorLowBit(SwapCtx &x, uint32_t address) {
  return (x.at<PackedDescriptor>(address).flags >> 5) & 1u;
}

/** Extract the eight-bit descriptor serial contribution, already shifted left
 * once. This is the actual compact wire key, not an arbitrary card ID. */
uint32_t descriptorSerialPart(SwapCtx &x, uint32_t address) {
  return ((x.at<PackedDescriptor>(address).serialAndFlags >> 6) & 255u) * 2u;
}

/** Execute the whole phase7E/7F/80 protocol5A step. Phase7F submits, returns7E;
 * phase7E delegates completion and returns0. Phase80 returns7F with no call.
 * Other phases return0. Never rewrite shared phase or normalize the phase80
 * result. Only phase7E/7F dereference the context; branch-likely slots matter.
 */
void advanceCommand5APhase(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const uint32_t context = x.arg(0);
  const uint32_t phase = x.c->r[5] = x.at<uint32_t>(x.addr(kStepPhase));
  if (phase == kPhaseFinish) {
    x.ret(ctx::source(x, context));
    x.c->r[4] = x.c->r[2] & 1u;
    invoke(x, step_fn::FinishPhase, 0x09EE6D30);
    x.ret(0);
  } else if (phase == kPhaseSubmit) {
    const uint32_t code =
        0x5A | ((ctx::source(x, context) & 1u) ? kOwnerFlag : 0);
    x.ret(code);
    enqueue(x, 0x09EE6D1C, code, 1, 0, 0);
    x.ret(kPhaseFinish);
  } else {
    x.c->r[3] = kPhaseInitial;
    x.ret(phase == kPhaseInitial ? kPhaseSubmit : 0);
  }
}

/** Walk the captured count backward, querying EACH ordinal twice. The low
 * physical-key bit comes from the first returned record and its serial part
 * from the second. Preserve calls/mutations between the reads and do not cache
 * either pointer. The signed loop uses wrapping decrement without a new cap. */
void queueCommand57ForOrdinals(SwapCtx &x) {
  CallbackFrame<3> frame(x);
  const uint32_t owner = x.arg(0);
  x.c->r[3] = x.at<uint32_t>(x.addr(kUnknownCount111CB4));
  uint32_t index = x.c->r[3] - 1u;
  x.c->r[18] = owner;
  x.c->r[17] = index;
  while (static_cast<int32_t>(index) >= 0) {
    x.c->r[4] = index + 1u;
    invoke(x, step_fn::LookupOrdinal, 0x09F2B06C);
    const uint32_t flags = x.at<PackedDescriptor>(x.c->r[2]).flags;
    x.c->r[4] = index + 1u;
    x.ret(flags << 26);
    x.c->r[16] = (flags >> 5) & 1u;
    invoke(x, step_fn::LookupOrdinal, 0x09F2B080);
    const uint32_t serial = descriptorSerialPart(x, x.c->r[2]);
    x.c->r[3] = x.c->r[16] + serial;
    const uint32_t code = header(Command::Protocol57, owner);
    x.ret(code);
    enqueue(x, 0x09F2B0BC, code, kOrdinalPacketParameter, x.c->r[3], 0);
    x.c->r[17] = --index;
  }
}

/** Resolve coordinate11, pack its current descriptor into protocol3F, then
 * notify36 with zero payload. The notification retains the queue's residual
 * args2/3 and full return effects; neither call is skipped on queue failure.
 * Original arg2 is Boolean only in its equality-to-zero sense. */
void queueCommand3FFromCoordinate11(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  const uint32_t owner = x.arg(0), index = x.arg(1), flag = x.arg(2);
  savedArguments(x, {flag, owner});
  x.c->r[5] = kCoordinate11;
  x.c->r[6] = index;
  invoke(x, step_fn::ResolveCoordinate, 0x09F2E88C);
  const uint32_t low = descriptorLowBit(x, x.c->r[2]);
  const uint32_t key = descriptorSerialPart(x, x.c->r[2]) + low;
  x.c->r[3] = flag == 0 ? kFalseFlagBit : 0;
  x.ret(x.c->r[3] | kDestinationPacketBits | low);
  enqueue(x, 0x09F2E8EC, static_cast<uint32_t>(Command::Protocol3F),
          ((key & kPackedKeyMask) << kPackedKeyShift) |
              kCoordinate11PacketBits | (owner & 1u),
          x.c->r[2], 0);
  x.c->r[4] = kCommand3FNotification;
  x.c->r[5] = 0;
  invoke(x, step_fn::Notify, 0x09F2E8F8);
}

/** Use native ZoneF lookup only as a signed success gate. Query card property
 * from metadata indexed by the ORIGINAL raw UID, not the found position or
 * owner. Nonzero property selects12, zero selects13. Queue3F truncates the
 * encoded UID to10 bits and owner to1 bit; success returns1 regardless of the
 * queue's residual result. Original native metadata arithmetic wraps32 bits. */
void queueCommand3FForZoneFKey(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  const uint32_t owner = x.arg(0), uid = x.arg(1);
  savedArguments(x, {uid, owner});
  invoke(x, step_fn::FindZoneF, 0x09F2F9CC);
  if (static_cast<int32_t>(x.c->r[2]) < 0) {
    x.ret(0);
    return;
  }
  x.c->r[3] = uid * 4u;
  x.ret(x.at<uint16_t>(x.addr(kPhysicalMetadata) + uid * 4u));
  x.c->r[4] = x.c->r[2] & kPhysicalIdMask;
  invoke(x, step_fn::QueryFC1C8, 0x09F2F9F0);
  const uint32_t zone =
      x.c->r[2] ? kPropertyTrueCoordinate : kPropertyFalseCoordinate;
  const uint32_t packed = ((uid & kPackedKeyMask) << kPackedKeyShift) |
                          kZoneFPacketBits | (owner & 1u);
  x.c->r[3] = packed;
  x.ret((zone << 1) | (owner & 1u));
  enqueue(x, 0x09F2FA30, static_cast<uint32_t>(Command::Protocol3F), packed,
          x.c->r[2], 0);
  x.ret(1);
}

/** Read only the low halfword at field-slot+0C after the original effective-ID
 * and property gates. Requery the effective ID after the property call. The
 * special ID5292 requires signed slot<5 and a low16 source-link result !=FFFF.
 * All failures return0; success retains the original owner-stride HI/LO and
 * scratch address residues. No value is inferred for the unknown slot field. */
void readSlotUnknown0CAfterProperty(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  const uint32_t owner = x.arg(0), slot = x.arg(1);
  savedArguments(x, {slot, owner});
  invoke(x, step_fn::EffectiveId, 0x09F4A9F0);
  x.c->r[4] = x.c->r[2];
  invoke(x, step_fn::QueryFC1F0, 0x09F4A9F8);
  if (!x.c->r[2]) {
    x.ret(0);
    return;
  }
  x.c->r[4] = owner;
  x.c->r[5] = slot;
  invoke(x, step_fn::EffectiveId, 0x09F4AA0C);
  x.c->r[3] = kSpecialSlotCard;
  if (x.c->r[2] == kSpecialSlotCard) {
    x.c->r[1] = static_cast<int32_t>(slot) < kMonsterZoneEnd;
    if (!x.c->r[1]) {
      x.ret(0);
      return;
    }
    x.c->r[4] = owner;
    x.c->r[5] = slot;
    invoke(x, step_fn::LocateSourceLink, 0x09F4AA38);
    x.c->r[3] = x.c->r[2] & kHalfMask;
    x.ret(kNoSourceLink);
    if (x.c->r[3] == kNoSourceLink) {
      x.ret(0);
      return;
    }
  }
  const uint32_t ownerBytes = (owner & 1u) * kPlayerRecordStride;
  const uint32_t base = x.moved(kFieldCardSlots, kModuleBase) + ownerBytes;
  x.c->hi = 0;
  x.c->lo = ownerBytes;
  x.c->r[3] = base + offsetof(SlotHalfword0C, unknown0C);
  x.c->r[4] = ownerBytes;
  x.ret(x.at<SlotHalfword0C>(base + slot * kFieldCardSlotStride).unknown0C);
}

/** Queue3B after the original effective-ID/property check. A nonzero arg2
 * forces mode1; zero requires the native unknown0C gate, and emits mode0 only
 * for a nonzero result. Preserve queue residues or the rejecting gate's exact
 * zero result, instead of claiming unconditional success. */
void queueCommand3BAfterProperty(SwapCtx &x) {
  CallbackFrame<3> frame(x);
  const uint32_t owner = x.arg(0), slot = x.arg(1), force = x.arg(2);
  savedArguments(x, {force, slot, owner});
  invoke(x, step_fn::EffectiveId, 0x09F306E0);
  x.c->r[4] = x.c->r[2];
  invoke(x, step_fn::QueryFC1F0, 0x09F306E8);
  if (!x.c->r[2])
    return;
  if (!force) {
    x.c->r[4] = owner;
    x.c->r[5] = slot;
    invoke(x, step_fn::SlotUnknown0C, 0x09F3072C);
    if (!x.c->r[2])
      return;
  }
  const uint32_t code = header(Command::Protocol3B, owner);
  x.ret(code);
  enqueue(x, force ? 0x09F3071C : 0x09F30758, code, slot & kHalfMask,
          force ? 1 : 0, 0);
}

// Keep "({" together for the official source scanner.
// clang-format off
SwapReg reg_QueueCommand30WithSignedOwner({"libduel_eng.QueueCommand30WithSignedOwner", "libduel_eng",
     offsetOf(0x09F28A10), queueCommand30WithSignedOwner});
SwapReg reg_QueueCommand25Mode2({"libduel_eng.QueueCommand25Mode2",
                                 "libduel_eng", offsetOf(0x09F28AE8),
                                 queueCommand25Mode2});
SwapReg reg_QueueCommand25Mode3({"libduel_eng.QueueCommand25Mode3",
                                 "libduel_eng", offsetOf(0x09F28B38),
                                 queueCommand25Mode3});
SwapReg reg_QueuePlayerStateBit1Change({"libduel_eng.QueuePlayerStateBit1Change", "libduel_eng",
     offsetOf(0x09F2BD28), queuePlayerStateBit1Change});
SwapReg reg_QueueFieldSlotBitChange({"libduel_eng.QueueFieldSlotBitChange",
                                     "libduel_eng", offsetOf(0x09F2C388),
                                     queueFieldSlotBitChange});
SwapReg reg_QueueCommand36UnlessPredicate({"libduel_eng.QueueCommand36UnlessPredicate", "libduel_eng",
     offsetOf(0x09F2CCE4), queueCommand36UnlessPredicate});
SwapReg reg_QueueCommand37ForSource({"libduel_eng.QueueCommand37ForSource",
                                     "libduel_eng", offsetOf(0x09F2CDC4),
                                     queueCommand37ForSource});
SwapReg reg_QueueCommand37ForEffect({"libduel_eng.QueueCommand37ForEffect",
                                     "libduel_eng", offsetOf(0x09F2CEC8),
                                     queueCommand37ForEffect});
SwapReg reg_QueueCommand37ForEffectKind({"libduel_eng.QueueCommand37ForEffectKind", "libduel_eng",
     offsetOf(0x09F2CF44), queueCommand37ForEffectKind});
SwapReg reg_QueueCommand38ForMatchingEffect({"libduel_eng.QueueCommand38ForMatchingEffect", "libduel_eng",
     offsetOf(0x09F2CFDC), queueCommand38ForMatchingEffect});
SwapReg reg_Phase5A({"libduel_eng.AdvanceCommand5APhase", "libduel_eng", offsetOf(0x09EE6CAC), advanceCommand5APhase});
SwapReg reg_Ordinal57({"libduel_eng.QueueCommand57ForOrdinals", "libduel_eng", offsetOf(0x09F2B03C), queueCommand57ForOrdinals});
SwapReg reg_Coordinate3F({"libduel_eng.QueueCommand3FFromCoordinate11", "libduel_eng", offsetOf(0x09F2E868), queueCommand3FFromCoordinate11});
SwapReg reg_Key3F({"libduel_eng.QueueCommand3FForZoneFKey", "libduel_eng", offsetOf(0x09F2F9B0), queueCommand3FForZoneFKey});
SwapReg reg_Unknown0C({"libduel_eng.ReadSlotUnknown0CAfterProperty", "libduel_eng", offsetOf(0x09F4A9D4), readSlotUnknown0CAfterProperty});
SwapReg reg_Property3B({"libduel_eng.QueueCommand3BAfterProperty", "libduel_eng", offsetOf(0x09F306BC), queueCommand3BAfterProperty});
// clang-format on
} // namespace
