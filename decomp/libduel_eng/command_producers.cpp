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
  SetPlayerBit1 = 0x52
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
// clang-format on
} // namespace
