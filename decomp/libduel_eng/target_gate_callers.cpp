/* EU callers of the shared "may target" predicate that check a field slot or
 * the target-override state first. See docs/tf1effects/TARGET_GATE_CALLERS.md. */
#include "callback_frame.h"
#include "duel_data.h"
#include "native_call.h"

namespace {
using namespace duel_eng;
namespace fn {
// (reference, player, zone) -> nonzero when the predicate accepts. Upstream
// inventory label "May target?"; its body is not part of this change.
constexpr uint32_t MayTargetFieldSlot = offsetOf(0x09F538AC);
} // namespace fn

/** Target reference as these callers read it. Bits 0 of byte 2 hold the player
 * and bits 6..11 of the halfword at +2 a six-bit kind; word 20 is read for two
 * kinds. Everything else is unmapped. */
struct TargetRef {
    uint8_t unknown00[2];
    uint16_t header02;
    uint8_t unknown04[16];
    uint16_t half14;
    uint16_t unknown16;
};
static_assert(sizeof(TargetRef) == 24 && offsetof(TargetRef, half14) == 20);

constexpr uint32_t kDuelSpecialStateWord08 = kDuelSpecialState + 8; // unmapped
constexpr uint32_t kCardIdMask = 0x1FFF;
constexpr uint32_t kMonsterSlotLimit = 5; // signed, exclusive
constexpr uint32_t kKindShift = 6, kKindMask = 0x3F;
constexpr uint32_t kKindA = 18, kKindB = 15;

namespace site {
constexpr uint32_t SlotThenPredicate = 0x09EBD3A0;
constexpr uint32_t RefSlotPredicate = 0x09EB9E68;
constexpr uint32_t SlotRefPredicate = 0x09EC44DC;
constexpr uint32_t OverrideKindA = 0x09ED4354;
constexpr uint32_t OverrideKindB = 0x09ED6A00;
} // namespace site

uint32_t specialUpper(SwapCtx &x) { return next_callbacks::upperAddress(x, offsetOf(kDuelSpecialState)); }
uint32_t specialWord(SwapCtx &x, uint32_t address) { return x.at<uint32_t>(x.moved(address, kModuleBase)); }
uint32_t playerOf(SwapCtx &x, uint32_t ref) { return x.at<TargetRef>(ref).header02 & 1; }

/** Reads the card id of (side, slot) leaving the registers the originals leave
 * in r2, r3, r7 and HI/LO from the player-stride multiply. */
uint32_t slotCardId(SwapCtx &x, uint32_t side, uint32_t slot) {
    const uint32_t offset = (side & 1) * kPlayerRecordStride;
    const uint32_t base = x.moved(kDuelPlayerRecords, kModuleBase) + offset;
    const uint32_t id = x.at<FieldCardSlot>(base + kFieldCardSlots - kDuelPlayerRecords + slot * kFieldCardSlotStride).cardIdAndFlags & kCardIdMask;
    x.c->hi = 0;
    x.c->lo = offset;
    x.c->r[7] = offset;
    x.c->r[3] = base;
    x.c->r[2] = id;
    return id;
}
/** Same read, but the original multiplies before it compares or loads: used
 * where nothing but the final result is visible before the call. */
uint32_t callPredicate(SwapCtx &x, uint32_t ref, uint32_t player, uint32_t zone, uint32_t returnSite) {
    x.c->r[4] = ref;
    x.c->r[5] = player;
    x.c->r[6] = zone;
    next_callbacks::callAt(x, fn::MayTargetFieldSlot, offsetOf(returnSite));
    return x.c->r[2];
}
bool signedBelowLimit(uint32_t slot) { return static_cast<int32_t>(slot) < static_cast<int32_t>(kMonsterSlotLimit); }

/** (reference, player, slot): occupied monster-zone slot, then the predicate. */
void slotThenPredicate(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t ref = x.arg(0), player = x.arg(1), slot = x.arg(2);
    const bool inRange = signedBelowLimit(slot);
    x.c->r[2] = inRange;
    if (!inRange) {
        x.ret(0);
        return;
    }
    x.c->r[3] = player & 1;
    if (!slotCardId(x, player, slot)) {
        x.ret(0);
        return;
    }
    x.ret(callPredicate(x, ref, player, slot, site::SlotThenPredicate) != 0);
}

/** (reference, player, slot): the reference's player must differ from the
 * argument, then the slot must be a monster zone and occupied. */
void refSlotPredicate(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t ref = x.arg(0), player = x.arg(1), slot = x.arg(2);
    const bool inRange = signedBelowLimit(slot);
    x.c->r[2] = inRange;
    x.c->r[2] = playerOf(x, ref);
    if (playerOf(x, ref) == player) {
        x.c->r[2] = 0;
        x.ret(0);
        return;
    }
    x.c->r[2] = inRange;
    if (!inRange) {
        x.c->r[2] = 0;
        x.ret(0);
        return;
    }
    x.c->r[3] = player & 1;
    if (!slotCardId(x, player, slot)) {
        x.ret(0);
        return;
    }
    x.ret(callPredicate(x, ref, player, slot, site::RefSlotPredicate) != 0);
}

/** (reference, player, slot): occupied slot first, then the reference's player,
 * then the monster-zone limit. */
void slotRefPredicate(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t ref = x.arg(0), player = x.arg(1), slot = x.arg(2);
    x.c->r[3] = player & 1;
    if (!slotCardId(x, player, slot)) {
        x.ret(0);
        return;
    }
    const uint32_t refPlayer = playerOf(x, ref);
    x.c->r[2] = refPlayer;
    if (refPlayer != player) {
        x.ret(0);
        return;
    }
    const bool inRange = signedBelowLimit(slot);
    x.c->r[2] = inRange;
    if (!inRange) {
        x.ret(0);
        return;
    }
    x.ret(callPredicate(x, ref, player, slot, site::SlotRefPredicate) != 0);
}

/** Reference of kind 18 with a nonzero word at +20 whose player is the opposite
 * of the override player: the predicate decides, with that player and zone. */
void overrideKindA(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t ref = x.arg(0);
    const TargetRef &r = x.at<TargetRef>(ref);
    const uint32_t kind = (r.header02 >> kKindShift) & kKindMask;
    x.c->r[3] = kind;
    if (kind != kKindA) {
        x.ret(0);
        return;
    }
    const uint32_t word = x.at<uint32_t>(ref + 20);
    x.c->r[2] = word;
    if (!word) {
        x.ret(0);
        return;
    }
    const uint32_t overridePlayer = specialWord(x, kTargetOverridePlayerA);
    const uint32_t player = playerOf(x, ref);
    const uint32_t opposite = 1 - player;
    x.c->r[5] = overridePlayer;
    x.c->r[3] = player;
    x.c->r[2] = opposite;
    if (overridePlayer != opposite) {
        x.ret(0);
        return;
    }
    x.c->r[2] = specialUpper(x);
    x.ret(callPredicate(x, ref, overridePlayer, specialWord(x, kTargetOverrideZoneA), site::OverrideKindA) != 0);
}

/** Reference of kind 15 on the override player's side with the unmapped state
 * word set: the predicate decides, then the halfword at +20 must be nonzero. */
void overrideKindB(SwapCtx &x) {
    CallbackFrame<1> frame(x);
    const uint32_t ref = x.arg(0);
    x.c->r[16] = ref + 20;
    const TargetRef &r = x.at<TargetRef>(ref);
    const uint32_t kind = (r.header02 >> kKindShift) & kKindMask;
    x.c->r[3] = kind;
    x.c->r[2] = kKindB;
    if (kind != kKindB) {
        x.c->r[2] = 0;
        x.ret(0);
        return;
    }
    const uint32_t overridePlayer = specialWord(x, kTargetOverridePlayerA);
    const uint32_t player = playerOf(x, ref);
    x.c->r[5] = overridePlayer;
    x.c->r[2] = player;
    if (overridePlayer != player) {
        x.ret(0);
        return;
    }
    const uint32_t state = specialWord(x, kDuelSpecialStateWord08);
    x.c->r[2] = state;
    if (!state) {
        x.ret(0);
        return;
    }
    x.c->r[2] = specialUpper(x);
    if (!callPredicate(x, ref, overridePlayer, specialWord(x, kTargetOverrideZoneA), site::OverrideKindB)) {
        x.ret(0);
        return;
    }
    x.ret(x.at<TargetRef>(ref).half14 != 0);
}

// clang-format off
SwapReg rSlot({"libduel_eng.MayTargetOccupiedMonsterSlot","libduel_eng",offsetOf(0x09EBD33C),slotThenPredicate});
SwapReg rRefSlot({"libduel_eng.MayTargetOppositeOccupiedMonsterSlot","libduel_eng",offsetOf(0x09EB9DF0),refSlotPredicate});
SwapReg rSlotRef({"libduel_eng.MayTargetOccupiedMonsterSlotOfReferencePlayer","libduel_eng",offsetOf(0x09EC4464),slotRefPredicate});
SwapReg rKindA({"libduel_eng.MayTargetOverrideKind18","libduel_eng",offsetOf(0x09ED42F0),overrideKindA});
SwapReg rKindB({"libduel_eng.MayTargetOverrideKind15","libduel_eng",offsetOf(0x09ED6998),overrideKindB});
// clang-format on
} // namespace
