/* Small EU callback gates. Names describe tested boundaries, not card lore. */
#include "callback_frame.h"
#include "card_descriptor.h"
#include "native_call.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t DispatchTrue = offsetOf(0x09F1AA4C);
constexpr uint32_t DispatchFalse = offsetOf(0x09F186FC);
constexpr uint32_t RemoveEntry = offsetOf(0x09F442E0);
constexpr uint32_t Query9FF5C = offsetOf(0x09F0B75C);
constexpr uint32_t RequestB88B4 = offsetOf(0x09F240B4);
constexpr uint32_t Next7B748 = offsetOf(0x09EE6F48);
constexpr uint32_t QueryCard6775 = offsetOf(0x09F4D2B8);
constexpr uint32_t QueueProtocol26 = offsetOf(0x09F28AB0);
constexpr uint32_t QueueProtocol25Mode2 = offsetOf(0x09F28AE8);
constexpr uint32_t Default267E8 = offsetOf(0x09E91FE8);
constexpr uint32_t QueryDCC04 = offsetOf(0x09F48404);
constexpr uint32_t PropertyFC1C8 = 0xFC1C8;
} // namespace fn
constexpr uint32_t kGlobalFlags = offsetOf(kDuelModeFlags);
constexpr uint32_t kProtocolModeByte = 0x10D0BA, kProtocolOwnerByte = 0x10D0A4;
constexpr uint32_t kMetadata = 0x110458, kPhysicalKeyMask = 0x1FF;
constexpr uint32_t kSpecialCard = 6775, kAmount3000 = 3000, kAmount500 = 500;
struct GateContext {
  uint8_t unknown00[12];
  uint16_t unknown0C;
  uint8_t unknown0E[6];
  uint16_t physicalKey;
};
static_assert(offsetof(GateContext, unknown0C) == 12 &&
              offsetof(GateContext, physicalKey) == 20 &&
              sizeof(GateContext) == 22);

/** Dispatch unchanged arguments on FULL arg2!=0, preserving the selected
 * callee's return, volatile registers and memory effects. Native16-byte ra
 * frame. */
void dispatchByThirdArgument(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const bool selected = x.arg(2) != 0;
  ctx::callAt(x, selected ? fn::DispatchTrue : fn::DispatchFalse,
              offsetOf(selected ? 0x09F1EFB4 : 0x09F1EFC4));
}

/** Remove every effect-list entry reachable from a slot's original halfword
 * head. Capture next BEFORE unlink/clear, preserve actual s0, and do not reload
 * the slot head or reread a node after the callee changes it. Empty list keeps
 * r2. */
void removeSlotEffectChain(SwapCtx &x) {
  CallbackFrame<1> frame(x);
  uint32_t index = x.at<FieldCardSlot>(x.arg(0)).effectListHead;
  x.c->r[4] = index;
  while (index) {
    x.c->r[3] = index * sizeof(CardEffectEntry);
    x.ret(x.moved(kDuelPlayerRecords, kModuleBase) + x.c->r[3]);
    const uint32_t next =
        x.at<CardEffectEntry>(x.moved(kCardEffectEntries, kModuleBase) +
                              index * sizeof(CardEffectEntry))
            .next;
    x.c->r[16] = next;
    ctx::callAt(x, fn::RemoveEntry, offsetOf(0x09F446B8));
    index = x.c->r[16];
    x.c->r[4] = index;
  }
}

/** Query only when global110444 has bit1 set and bit0 clear. r3 retains the
 * full flags word; r2=1 enters the callee. All rejected combinations return0.
 */
void queryWhenGlobalBit1WithoutBit0(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const uint32_t flags = x.c->r[3] = x.at<uint32_t>(x.addr(kGlobalFlags));
  if ((flags & 3u) == 2) {
    x.ret(1);
    ctx::callAt(x, fn::Query9FF5C, offsetOf(0x09F0B894));
  } else {
    x.ret(0);
  }
}

/** Call the native coordinate13 request only for a nonzero deck count.
 * Address through owner&1, but pass the original full owner to the request.
 * Empty deck leaves incoming r2 and the native stride/address residues. */
void requestCoordinate13WhenDeckNonempty(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const uint32_t stride = (x.arg(0) & 1u) * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = stride;
  x.c->r[5] = stride;
  x.c->r[3] =
      x.at<uint32_t>(descriptorPlayerRecord(x, x.arg(0)) + kRecordDeckCount);
  if (x.c->r[3]) {
    x.c->r[5] = 13;
    x.c->r[6] = 0;
    ctx::callAt(x, fn::RequestB88B4, offsetOf(0x09F1BAA8));
  }
}

/** Reject global bit0 without dereferencing context; otherwise require its
 * unknown0C halfword and enter Next7B748 with r2 retaining that halfword. No
 * Boolean normalization is applied to an accepted callee return. */
void dispatchWhenUnknown0CAndGlobalBit0Clear(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  if (x.at<uint32_t>(x.addr(kGlobalFlags)) & 1u) {
    x.ret(0);
    return;
  }
  x.ret(x.at<GateContext>(x.arg(0)).unknown0C);
  if (x.c->r[2])
    ctx::callAt(x, fn::Next7B748, offsetOf(0x09F5F844));
}

/** Save both full original inputs, query native card6775 presence/count, then
 * restore ONLY arg0/1 before Next7B748 when the full result is nonzero. A zero
 * result returns0. Residual other arguments come from the query, not defaults.
 */
void dispatchWhenCard6775QueryNonzero(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  const uint32_t first = x.arg(0), second = x.arg(1);
  x.c->r[17] = first;
  x.c->r[16] = second;
  x.c->r[4] = kSpecialCard;
  ctx::callAt(x, fn::QueryCard6775, offsetOf(0x09F60C10));
  if (!x.c->r[2]) {
    x.ret(0);
    return;
  }
  x.c->r[4] = first;
  x.c->r[5] = second;
  ctx::callAt(x, fn::Next7B748, offsetOf(0x09F60C24));
}

/** Queue protocol26 amount3000 for the current context owner, then reread its
 * owner AFTER the first call and queue for1-newOwner. Context mutation and all
 * callee clobbers are observable. The second call enters with r2=1/r3=newOwner;
 * this producer returns0 after both calls. */
void queueProtocol26ForBothContextOwners(SwapCtx &x) {
  CallbackFrame<1> frame(x);
  const uint32_t context = x.arg(0);
  x.ret(ctx::source(x, context));
  x.c->r[16] = context;
  x.c->r[4] = x.c->r[2] & 1u;
  x.c->r[5] = kAmount3000;
  ctx::callAt(x, fn::QueueProtocol26, offsetOf(0x09F60224));
  x.c->r[3] = ctx::source(x, context) & 1u;
  x.ret(1);
  x.c->r[4] = 1u - x.c->r[3];
  x.c->r[5] = kAmount3000;
  ctx::callAt(x, fn::QueueProtocol26, offsetOf(0x09F6023C));
  x.ret(0);
}

/** Protocol-mode byte bit1 selects the original protocol25 mode2 amount500
 * path; its owner comes from another byte's low bit. Return1 after that call.
 * Otherwise keep r2=0 and delegate to the native default with original args. */
void dispatchProtocol500OrDefault(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.ret((x.at<uint8_t>(x.addr(kProtocolModeByte)) >> 1) & 1u);
  if (x.c->r[2]) {
    x.ret(x.at<uint8_t>(x.addr(kProtocolOwnerByte)));
    x.c->r[4] = x.c->r[2] & 1u;
    x.c->r[5] = kAmount500;
    ctx::callAt(x, fn::QueueProtocol25Mode2, offsetOf(0x09E94194));
    x.ret(1);
  } else {
    ctx::callAt(x, fn::Default267E8, offsetOf(0x09E941A4));
  }
}

/** A null previous context returns0 without reading either pointer. Otherwise
 * compare their owner bits, and only for different owners query the PREVIOUS
 * context (arg0=arg1). Return whether the callee's bit1 is set, not its raw
 * word. */
void queryPreviousContextBit1ForOtherOwner(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  if (!x.arg(1)) {
    x.ret(0);
    return;
  }
  x.ret(ctx::owner(x, x.arg(0)));
  x.c->r[3] = ctx::owner(x, x.arg(1));
  if (x.c->r[3] == x.c->r[2]) {
    x.ret(0);
    return;
  }
  x.c->r[4] = x.arg(1);
  ctx::callAt(x, fn::QueryDCC04, offsetOf(0x09ED9E54));
  x.ret((x.c->r[2] & 2u) != 0);
}

/** Event8 reads the masked9-bit physical key from context+20, resolves its
 * metadata card halfword and queries PropertyFC1C8(card&1FFF). Other events
 * return0. Preserve the byte/halfword widths, shifted r3 and raw-card r2; do
 * not substitute context.cardId or normalize the property result. */
void queryMetadataPropertyForEvent8(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[3] = ctx::event(x, x.arg(0));
  if (x.c->r[3] != 8) {
    x.ret(0);
    return;
  }
  const uint32_t key =
      x.at<GateContext>(x.arg(0)).physicalKey & kPhysicalKeyMask;
  x.c->r[3] = key * 4u;
  x.ret(x.at<uint16_t>(x.addr(kMetadata) + x.c->r[3]));
  x.c->r[4] = x.c->r[2] & kDescriptorIdMask;
  ctx::callAt(x, fn::PropertyFC1C8, offsetOf(0x09EE00B4));
}

// Keep adjacent registration delimiters for the official source scanner.
// clang-format off
SwapReg reg_Third({"libduel_eng.DispatchByThirdArgument", "libduel_eng", offsetOf(0x09F1EFA0), dispatchByThirdArgument});
SwapReg reg_Chain({"libduel_eng.RemoveSlotEffectChain", "libduel_eng", offsetOf(0x09F44690), removeSlotEffectChain});
SwapReg reg_Flags({"libduel_eng.QueryWhenGlobalBit1WithoutBit0", "libduel_eng", offsetOf(0x09F0B860), queryWhenGlobalBit1WithoutBit0});
SwapReg reg_Deck({"libduel_eng.RequestCoordinate13WhenDeckNonempty", "libduel_eng", offsetOf(0x09F1BA6C), requestCoordinate13WhenDeckNonempty});
SwapReg reg_Field({"libduel_eng.DispatchWhenUnknown0CAndGlobalBit0Clear", "libduel_eng", offsetOf(0x09F5F810), dispatchWhenUnknown0CAndGlobalBit0Clear});
SwapReg reg_Card({"libduel_eng.DispatchWhenCard6775QueryNonzero", "libduel_eng", offsetOf(0x09F60BF0), dispatchWhenCard6775QueryNonzero});
SwapReg reg_Pair({"libduel_eng.QueueProtocol26ForBothContextOwners", "libduel_eng", offsetOf(0x09F60204), queueProtocol26ForBothContextOwners});
SwapReg reg_Mode({"libduel_eng.DispatchProtocol500OrDefault", "libduel_eng", offsetOf(0x09E94160), dispatchProtocol500OrDefault});
SwapReg reg_Previous({"libduel_eng.QueryPreviousContextBit1ForOtherOwner", "libduel_eng", offsetOf(0x09ED9E18), queryPreviousContextBit1ForOtherOwner});
SwapReg reg_Event({"libduel_eng.QueryMetadataPropertyForEvent8", "libduel_eng", offsetOf(0x09EE0070), queryMetadataPropertyForEvent8});
// clang-format on
} // namespace
