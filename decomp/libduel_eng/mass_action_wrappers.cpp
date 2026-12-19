/* EU wrappers around the shared mass-action routine (upstream inventory label
 * "Mass action"). See docs/tf1effects/MASS_ACTION_WRAPPERS.md. */
#include "callback_frame.h"
#include "effect_context.h"
#include "native_call.h"

namespace {
using namespace duel_eng;
namespace fn {
// (context, slot mask, destination, flags) -> mask of the slots that were
// accepted. Slot bit n is (side << 4) + slot; the full routine is not part of
// this file.
constexpr uint32_t ApplyMassAction = offsetOf(0x09F35580);
} // namespace fn

// Instruction after the mass-action call in each non-tail wrapper (EU
// addresses; offsetOf() relocates them for every module copy).
namespace site {
constexpr uint32_t GraveyardAcceptsSlot = 0x09F361B8;
constexpr uint32_t WithoutFirstHalfword = 0x09F36268;
constexpr uint32_t SlotWithoutFirstHalfword = 0x09F36210;
constexpr uint32_t DestinationAcceptsSlot = 0x09F362B8;
constexpr uint32_t BoundedSlot = 0x09F35AE4;
constexpr uint32_t ReleaseMaskedCards = 0x09F36048;
} // namespace site

// Destination codes shared with the field-action entry points (historical
// plugin notes: hand, deck top, graveyard and banished zones).
enum Destination : uint32_t {
    DestinationHand = 0x0B,
    DestinationDeckTop = 0x0D,
    DestinationGraveyard = 0x0E,
    DestinationBanished = 0x0F,
};
constexpr uint32_t kNoFlags = 0;
constexpr uint32_t kReleaseFlags = 0x1000; // historical notes: release at resolution
constexpr uint32_t kBoundedProbeMode = 10;
constexpr uint32_t kMismatchedSideFlag = 0x40000;
constexpr uint32_t kSlotsPerSideShift = 4;
constexpr uint32_t kBoundedSlotLimit = 11; // exclusive, signed comparison

/** Context block built on the stack by the release wrapper. Only the first
 * three bytes are known to be consumed by the mass-action routine. */
struct TemporaryContext {
    uint16_t unknown00;
    uint8_t flags02; // bit 0 is set from the low bit of the wrapper argument
    uint8_t unknown03;
    uint8_t unknown04[20];
};
static_assert(sizeof(TemporaryContext) == 24);
constexpr uint32_t kTemporaryContextFrame = 48;
constexpr uint32_t kTemporaryContextOffset = 24;
constexpr uint32_t kSavedReturnOffset = 12;

uint32_t slotIndex(uint32_t side, uint32_t slot) { return slot + (side << kSlotsPerSideShift); }
uint32_t slotBit(uint32_t index) { return 1u << (index & 31); }

/** Tail call: the routine's result and registers are the wrapper's own. */
void tailMassAction(SwapCtx &x, uint32_t destination, uint32_t flags) {
    x.ret(contextCall(x, fn::ApplyMassAction, x.arg(0), x.arg(1), destination, flags));
}

void massActionToHand(SwapCtx &x) { tailMassAction(x, DestinationHand, kNoFlags); }
void massActionToDeckTop(SwapCtx &x) { tailMassAction(x, DestinationDeckTop, kNoFlags); }
void massActionToGraveyard(SwapCtx &x) { tailMassAction(x, DestinationGraveyard, kNoFlags); }
/** Argument 2 is forwarded as the flags word. */
void massActionToBanished(SwapCtx &x) { tailMassAction(x, DestinationBanished, x.arg(2)); }

/** Non-tail call with the original's return site (module-relative), so the link
 * register and residual arguments match at the native boundary. Arguments 4..7
 * stay live as received. */
uint32_t callMassAction(SwapCtx &x, uint32_t context, uint32_t mask, uint32_t destination,
                        uint32_t flags, uint32_t returnSite) {
    x.c->r[4] = context;
    x.c->r[5] = mask;
    x.c->r[6] = destination;
    x.c->r[7] = flags;
    next_callbacks::callAt(x, fn::ApplyMassAction, offsetOf(returnSite));
    return x.c->r[2];
}
/** Runs the routine for one slot bit and reports whether that bit was accepted. */
bool acceptsSlot(SwapCtx &x, uint32_t bit, uint32_t destination, uint32_t flags,
                 uint32_t returnSite) {
    return (bit & callMassAction(x, x.arg(0), bit, destination, flags, returnSite)) != 0;
}

/** (context, side, slot, flags): is the slot accepted for the graveyard? The
 * flags word is argument 3 unchanged. */
void graveyardAcceptsSlot(SwapCtx &x) {
    CallbackFrame<1> frame(x);
    const uint32_t index = slotIndex(x.arg(1), x.arg(2)), bit = slotBit(index);
    x.c->r[2] = 1;
    x.c->r[3] = index;
    x.c->r[16] = bit;
    x.ret(acceptsSlot(x, bit, DestinationGraveyard, x.arg(3), site::GraveyardAcceptsSlot));
}

/** Runs the routine for one slot bit on a context whose first halfword is
 * cleared for the duration of the call and restored afterwards. */
template <typename Probe> auto withClearedFirstHalfword(SwapCtx &x, uint32_t context, Probe call) {
    const uint16_t saved = x.at<uint16_t>(context);
    x.at<uint16_t>(context) = 0;
    const auto result = call();
    x.at<uint16_t>(context) = saved;
    return result;
}

/** (context, mask): the whole-mask routine for the graveyard with the context's
 * first halfword cleared. */
void massActionToGraveyardWithoutFirstHalfword(SwapCtx &x) {
    CallbackFrame<2> frame(x);
    const uint32_t context = x.arg(0);
    x.c->r[16] = x.at<uint16_t>(context);
    x.c->r[17] = context;
    x.ret(withClearedFirstHalfword(x, context, [&] {
        return callMassAction(x, context, x.arg(1), DestinationGraveyard, kNoFlags, site::WithoutFirstHalfword);
    }));
}

/** (context, side, slot): single-slot form of the previous wrapper. */
void graveyardAcceptsSlotWithoutFirstHalfword(SwapCtx &x) {
    CallbackFrame<3> frame(x);
    const uint32_t context = x.arg(0);
    const uint32_t index = slotIndex(x.arg(1), x.arg(2)), bit = slotBit(index);
    x.c->r[2] = 1;
    x.c->r[3] = index;
    x.c->r[16] = x.at<uint16_t>(context);
    x.c->r[17] = bit;
    x.c->r[18] = context;
    x.ret(withClearedFirstHalfword(x, context, [&] {
        return acceptsSlot(x, bit, DestinationGraveyard, kNoFlags, site::SlotWithoutFirstHalfword);
    }));
}

/** (context, side, slot, otherSide, destination): the destination comes from
 * argument 4 and a mismatch between side and argument 3 adds a flag. */
void destinationAcceptsSlot(SwapCtx &x) {
    CallbackFrame<1> frame(x);
    const uint32_t side = x.arg(1);
    const uint32_t index = slotIndex(side, x.arg(2)), bit = slotBit(index);
    x.c->r[2] = 1;
    x.c->r[3] = index;
    x.c->r[16] = bit;
    const uint32_t flags = side == x.arg(3) ? kNoFlags : kMismatchedSideFlag;
    x.ret(acceptsSlot(x, bit, x.arg(4), flags, site::DestinationAcceptsSlot));
}

/** (context, side, slot): slots from 11 upwards (signed) are rejected without
 * calling the routine. */
void graveyardAcceptsBoundedSlot(SwapCtx &x) {
    CallbackFrame<1> frame(x);
    const uint32_t index = slotIndex(x.arg(1), x.arg(2)), bit = slotBit(index);
    const bool inRange = static_cast<int32_t>(x.arg(2)) < static_cast<int32_t>(kBoundedSlotLimit);
    x.c->r[1] = inRange;
    x.c->r[2] = 1;
    x.c->r[3] = index;
    x.c->r[16] = bit;
    if (!inRange) {
        x.ret(0);
        return;
    }
    x.ret(acceptsSlot(x, bit, DestinationGraveyard, kBoundedProbeMode, site::BoundedSlot));
}

/** (flag, mask): release the masked cards through a zeroed temporary context
 * whose flag bit comes from the low bit of argument 0. */
void releaseMaskedCards(SwapCtx &x) {
    GuestStack frame(x, kTemporaryContextFrame);
    const uint32_t context = frame.addr() + kTemporaryContextOffset;
    const uint32_t returnAddress = x.c->r[31];
    x.at<uint32_t>(frame.addr() + kSavedReturnOffset) = returnAddress;
    auto &block = x.at<TemporaryContext>(context);
    block = TemporaryContext{};
    const uint32_t flag = x.arg(0) & 1;
    block.flags02 = static_cast<uint8_t>(flag);
    x.c->r[2] = flag;
    x.c->r[3] = flag;
    x.c->r[6] = 0;
    x.ret(callMassAction(x, context, x.arg(1), DestinationGraveyard, kReleaseFlags, site::ReleaseMaskedCards));
    x.c->r[31] = x.at<uint32_t>(frame.addr() + kSavedReturnOffset);
}

// clang-format off
SwapReg rBanished({"libduel_eng.MassActionToBanished","libduel_eng",offsetOf(0x09F35D28),massActionToBanished});
SwapReg rHand({"libduel_eng.MassActionToHand","libduel_eng",offsetOf(0x09F35DFC),massActionToHand});
SwapReg rDeckTop({"libduel_eng.MassActionToDeckTop","libduel_eng",offsetOf(0x09F35E90),massActionToDeckTop});
SwapReg rGraveyard({"libduel_eng.MassActionToGraveyard","libduel_eng",offsetOf(0x09F36234),massActionToGraveyard});
SwapReg rGraveyardSlot({"libduel_eng.GraveyardAcceptsSlot","libduel_eng",offsetOf(0x09F36190),graveyardAcceptsSlot});
SwapReg rGraveyardNoHalf({"libduel_eng.MassActionToGraveyardWithoutFirstHalfword","libduel_eng",offsetOf(0x09F36240),massActionToGraveyardWithoutFirstHalfword});
SwapReg rGraveyardSlotNoHalf({"libduel_eng.GraveyardAcceptsSlotWithoutFirstHalfword","libduel_eng",offsetOf(0x09F361D0),graveyardAcceptsSlotWithoutFirstHalfword});
SwapReg rDestinationSlot({"libduel_eng.DestinationAcceptsSlot","libduel_eng",offsetOf(0x09F36280),destinationAcceptsSlot});
SwapReg rBoundedSlot({"libduel_eng.GraveyardAcceptsBoundedSlot","libduel_eng",offsetOf(0x09F35AA8),graveyardAcceptsBoundedSlot});
SwapReg rRelease({"libduel_eng.ReleaseMaskedCards","libduel_eng",offsetOf(0x09F35FFC),releaseMaskedCards});
// clang-format on
} // namespace
