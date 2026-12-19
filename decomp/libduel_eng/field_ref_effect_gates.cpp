/* EU gates that test one field-slot reference and then ask the shared "no effect
 * 4022" predicate. See docs/tf1effects/FIELD_REF_EFFECT_GATES.md. */
#include "callback_frame.h"
#include "duel_data.h"
#include "native_call.h"

namespace {
using namespace duel_eng;
namespace fn {
// (reference) -> true when the referenced field card does not carry effect code
// 4022 (it asks the shared effect lookup with that code and negates the result).
constexpr uint32_t LacksEffect4022 = offsetOf(0x09ED3010);
} // namespace fn

/** Reference to one field slot: byte 2 holds the player in bit 0 and the slot in
 * bits 1..5. The other bytes are not read by these gates. */
struct FieldSlotRef {
    uint8_t unknown00[2];
    uint8_t coordinate;
};
static_assert(sizeof(FieldSlotRef) == 3);

/** Per-player record head read by one gate. */
struct PlayerRecordHead {
    uint8_t unknown00[0x10];
    uint32_t unknown10;
};
static_assert(sizeof(PlayerRecordHead) == 0x14);

// Return sites after the native calls (EU addresses, relocated by offsetOf()).
namespace site {
constexpr uint32_t UnknownSlotWordZero = 0x09EDF240;
constexpr uint32_t PreflightThenWord = 0x09EE13E0;
constexpr uint32_t StateFlagsClear = 0x09EDC1B0;
constexpr uint32_t PreflightThenRecord = 0x09EDA2C0;
constexpr uint32_t PlayerFlagClear = 0x09EE24D0;
} // namespace site

constexpr uint32_t kPlayerBit = 1;
constexpr uint32_t kSlotShift = 1;
constexpr uint32_t kSlotMask = 0x1F;
constexpr uint32_t kPlayerFlagBit19 = 1u << 19;
constexpr uint32_t kRecordWordOffset = 0x10;
constexpr uint32_t kFieldSlotWord0COffset = 0x0C;
constexpr uint32_t kFieldSlotUnknown06Offset = 0x06;

struct Decoded {
    uint32_t byte, player, slot;
};
Decoded decode(SwapCtx &x, uint32_t reference) {
    const uint32_t byte = x.at<FieldSlotRef>(reference).coordinate;
    return {byte, byte & kPlayerBit, (byte >> kSlotShift) & kSlotMask};
}
uint32_t playerOffset(uint32_t player) { return player * kPlayerRecordStride; }
uint32_t slotsBase(SwapCtx &x) { return x.moved(kFieldCardSlots, kModuleBase); }
uint32_t recordsBase(SwapCtx &x) { return x.moved(kDuelPlayerRecords, kModuleBase); }

/** Product register pair the original leaves from its player-stride multiply. */
void setProduct(SwapCtx &x, uint32_t product) {
    x.c->hi = 0;
    x.c->lo = product;
}
uint32_t callLacksEffect(SwapCtx &x, uint32_t reference, uint32_t returnSite) {
    x.c->r[4] = reference;
    next_callbacks::callAt(x, fn::LacksEffect4022, offsetOf(returnSite));
    return x.c->r[2];
}

/** Occupied-by-unknown06 gate: a zero halfword at +6 of the referenced slot
 * hands over to the effect predicate; any other value returns false. */
void unknown06ZeroThenLacksEffect(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t reference = x.arg(0);
    const Decoded d = decode(x, reference);
    const uint32_t offset = playerOffset(d.player);
    const uint32_t base = slotsBase(x) + kFieldSlotUnknown06Offset + offset;
    const uint32_t value = x.at<uint16_t>(base + d.slot * kFieldCardSlotStride);
    x.c->r[8] = d.byte;
    x.c->r[7] = offset;
    x.c->r[6] = base;
    x.c->r[3] = d.slot;
    setProduct(x, offset);
    x.c->r[2] = 0;
    if (value) {
        x.ret(0);
        return;
    }
    x.ret(callLacksEffect(x, reference, site::UnknownSlotWordZero));
}

/** Effect predicate first, then true when the slot's word at +0x0C is nonzero. */
void lacksEffectAndSlotWord0CNonzero(SwapCtx &x) {
    CallbackFrame<1> frame(x);
    const uint32_t reference = x.arg(0);
    x.c->r[16] = reference;
    if (!callLacksEffect(x, reference, site::PreflightThenWord)) {
        x.ret(0);
        return;
    }
    const Decoded d = decode(x, reference);
    const uint32_t offset = playerOffset(d.player);
    const uint32_t base = slotsBase(x) + kFieldSlotWord0COffset + offset;
    x.c->r[6] = d.byte;
    x.c->r[5] = offset;
    x.c->r[4] = base;
    x.c->r[3] = d.slot;
    setProduct(x, offset);
    x.ret(x.at<uint32_t>(base + d.slot * kFieldCardSlotStride) != 0);
}

/** State flags bits 22 and 23 of the slot both clear: ask the effect predicate. */
void stateFlagsClearThenLacksEffect(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t reference = x.arg(0);
    const Decoded d = decode(x, reference);
    const uint32_t offset = playerOffset(d.player);
    const uint32_t base = slotsBase(x) + offsetof(FieldCardSlot, stateFlags) + offset;
    const uint32_t flags = x.at<uint32_t>(base + d.slot * kFieldCardSlotStride);
    const uint32_t set22 = (flags >> 22) & 1, set23 = (flags >> 23) & 1;
    x.c->r[8] = d.byte;
    x.c->r[7] = offset;
    x.c->r[6] = base;
    x.c->r[3] = set22;
    setProduct(x, offset);
    x.c->r[2] = set22 + set23;
    if (set22 + set23) {
        x.ret(0);
        return;
    }
    x.ret(callLacksEffect(x, reference, site::StateFlagsClear));
}

/** Effect predicate first, then true when the unknown word at +0x10 of the
 * referenced player's record or of the other player's record is nonzero. */
void lacksEffectAndEitherRecordWordNonzero(SwapCtx &x) {
    CallbackFrame<1> frame(x);
    const uint32_t reference = x.arg(0);
    x.c->r[16] = reference;
    if (!callLacksEffect(x, reference, site::PreflightThenRecord)) {
        x.ret(0);
        return;
    }
    const uint32_t byte = x.at<FieldSlotRef>(reference).coordinate;
    const uint32_t player = byte & kPlayerBit;
    const uint32_t records = recordsBase(x);
    const auto word = [&](uint32_t p) {
        return x.at<PlayerRecordHead>(records + playerOffset(p)).unknown10;
    };
    x.c->r[3] = records + kRecordWordOffset;
    x.c->r[4] = kPlayerRecordStride;
    x.c->r[5] = player;
    setProduct(x, playerOffset(player));
    x.c->r[2] = 1;
    if (word(player)) {
        x.ret(1);
        return;
    }
    const uint32_t other = (1 - player) & kPlayerBit;
    setProduct(x, playerOffset(other));
    x.ret(word(other) != 0);
}

/** Player state flag 19 clear and the slot's unknown06 halfword zero: ask the
 * effect predicate; otherwise false. */
void playerFlagClearThenLacksEffect(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t reference = x.arg(0);
    const Decoded d = decode(x, reference);
    const uint32_t offset = playerOffset(d.player);
    const uint32_t flags =
        x.at<DuelPlayerStateFlags>(recordsBase(x) + offset).flags;
    x.c->r[7] = d.byte;
    x.c->r[6] = offset;
    x.c->r[3] = kPlayerRecordStride;
    setProduct(x, offset);
    if (flags & kPlayerFlagBit19) {
        x.c->r[2] = 0;
        x.ret(0);
        return;
    }
    const uint32_t slotOffset = d.slot * kFieldCardSlotStride;
    x.c->r[3] = slotOffset;
    const uint32_t address = slotsBase(x) + kFieldSlotUnknown06Offset + offset + slotOffset;
    if (x.at<uint16_t>(address)) {
        x.c->r[2] = 0;
        x.ret(0);
        return;
    }
    x.c->r[2] = 0;
    x.ret(callLacksEffect(x, reference, site::PlayerFlagClear));
}

// clang-format off
SwapReg rUnknown06({"libduel_eng.FieldSlotUnknown06ZeroAndLacksEffect4022","libduel_eng",offsetOf(0x09EDF1E0),unknown06ZeroThenLacksEffect});
SwapReg rWord0C({"libduel_eng.LacksEffect4022AndSlotWord0CNonzero","libduel_eng",offsetOf(0x09EE13CC),lacksEffectAndSlotWord0CNonzero});
SwapReg rStateFlags({"libduel_eng.FieldSlotStateFlagsClearAndLacksEffect4022","libduel_eng",offsetOf(0x09EDC144),stateFlagsClearThenLacksEffect});
SwapReg rRecordWord({"libduel_eng.LacksEffect4022AndEitherRecordWordNonzero","libduel_eng",offsetOf(0x09EDA2AC),lacksEffectAndEitherRecordWordNonzero});
SwapReg rPlayerFlag({"libduel_eng.PlayerFlag19ClearAndLacksEffect4022","libduel_eng",offsetOf(0x09EE2450),playerFlagClearThenLacksEffect});
// clang-format on
} // namespace
