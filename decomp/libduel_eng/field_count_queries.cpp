/* EU field counts and predicates. See docs/tf1effects/FIELD_COUNT_QUERIES.md. */
#include "card_descriptor.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace field_query_fn {
constexpr uint32_t ActiveCount = 0xE1220, MinimumNonzero = 0xE1718;
constexpr uint32_t CountWithExclusion = 0xE193C, Property = 0xDF5F4;
constexpr uint32_t ProtectionGate = 0xE415C, FindSpellTrap = 0xE0988;
}
constexpr uint32_t kProtectionCardId = 0x12BE;
constexpr uint32_t kBothPlayers = 2;
constexpr uint32_t kMonsterSlots = 5;
constexpr uint32_t kSpellTrapEnd = 10;

uint32_t callField(SwapCtx &x, uint32_t fn, uint32_t player, uint32_t slot, uint32_t property) {
    return x.callLocal(fn, player, slot, property, x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
const FieldCardSlot &querySlot(SwapCtx &x, uint32_t record, uint32_t index) {
    return x.at<FieldCardSlot>(record + (kFieldCardSlots-kDuelPlayerRecords) + index*kFieldCardSlotStride);
}
bool occupied(const FieldCardSlot &slot) { return (slot.cardIdAndFlags & kDescriptorIdMask) != 0; }

/* a0=criterion. Sum native per-player results in player order, with word wrap. */
void swap_CountActiveAcrossPlayers(SwapCtx &x) {
    const uint32_t criterion = x.arg(0);
    GuestStack frame(x, 16);
    const uint32_t first = descriptorCall(x, field_query_fn::ActiveCount, 0, criterion);
    x.ret(first + descriptorCall(x, field_query_fn::ActiveCount, 1, criterion));
}
SwapReg reg_CountActiveAcrossPlayers({"libduel_eng.CountActiveAcrossPlayers", MODULE,
    offsetOf(0x09F4CBE4), swap_CountActiveAcrossPlayers});

/* a0=criterion. Zero means no result; otherwise choose signed minimum. */
void swap_MinimumNonzeroAcrossPlayers(SwapCtx &x) {
    const uint32_t criterion = x.arg(0);
    GuestStack frame(x, 16);
    const uint32_t first = descriptorCall(x, field_query_fn::MinimumNonzero, 0, criterion);
    const uint32_t second = descriptorCall(x, field_query_fn::MinimumNonzero, 1, criterion);
    if (first == 0 || second == 0) {
        x.ret(first == 0 ? second : first);
        return;
    }
    const bool firstIsSmaller = static_cast<int32_t>(first) < static_cast<int32_t>(second);
    x.ret(firstIsSmaller ? first : second);
}
SwapReg reg_MinimumNonzeroAcrossPlayers({"libduel_eng.MinimumNonzeroAcrossPlayers", MODULE,
    offsetOf(0x09F4D0D4), swap_MinimumNonzeroAcrossPlayers});

/* a0=criterion. Pass the native no-exclusion sentinel on both sides. */
void swap_CountCriterionAcrossPlayers(SwapCtx &x) {
    const uint32_t criterion = x.arg(0);
    GuestStack frame(x, 16);
    uint32_t total = 0;
    for (uint32_t side = 0; side < kBothPlayers; ++side)
        total += callField(x, field_query_fn::CountWithExclusion, side, criterion, kNoZoneIndex);
    x.ret(total);
}
SwapReg reg_CountCriterionAcrossPlayers({"libduel_eng.CountCriterionAcrossPlayers", MODULE,
    offsetOf(0x09F4D2B8), swap_CountCriterionAcrossPlayers});

/* a0=player, a1=full property. Test all eleven positions through the
 * native property helper; optional secondary gate is evaluated on hits only. */
uint32_t countFieldProperty(SwapCtx &x, bool excludeProtected) {
    const uint32_t player = x.arg(0), property = x.arg(1);
    GuestStack frame(x, 32);
    uint32_t count = 0;
    for (uint32_t i = 0; i < kFieldZoneCount; ++i) {
        if (!callField(x, field_query_fn::Property, player, i, property)) continue;
        if (!excludeProtected || !descriptorCall(x, field_query_fn::ProtectionGate, player, i)) ++count;
    }
    return count;
}
void swap_CountFieldProperty(SwapCtx &x) { x.ret(countFieldProperty(x, false)); }
void swap_CountUnprotectedFieldProperty(SwapCtx &x) { x.ret(countFieldProperty(x, true)); }
SwapReg reg_CountFieldProperty({"libduel_eng.CountFieldImportedProperty", MODULE,
    offsetOf(0x09F4D840), swap_CountFieldProperty});
SwapReg reg_CountUnprotectedFieldProperty({"libduel_eng.CountUnprotectedFieldImportedProperty", MODULE,
    offsetOf(0x09F4D8B4), swap_CountUnprotectedFieldProperty});

/* The native search returns a signed index; nonnegative means found. */
void swap_HasFieldCard12BE(SwapCtx &x) {
    GuestStack frame(x, 16);
    x.ret(static_cast<int32_t>(descriptorCall(x, field_query_fn::FindSpellTrap, x.arg(0), kProtectionCardId)) >= 0);
}
SwapReg reg_HasFieldCard12BE({"libduel_eng.HasFieldCard12BE", MODULE,
    offsetOf(0x09F4DA6C), swap_HasFieldCard12BE});

/* a0=player. Compare full requested words to raw slot halfwords; do not
 * normalize the native position/visibility fields to Boolean. */
template <typename Matches>
uint32_t countOccupiedMonsters(SwapCtx &x, Matches matches) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0));
    uint32_t count = 0;
    for (uint32_t index = 0; index < kMonsterSlots; ++index) {
        const auto &slot = querySlot(x, record, index);
        if (occupied(slot) && matches(slot))
            ++count;
    }
    return count;
}

void swap_CountMonsterSlotFields(SwapCtx &x) {
    const uint32_t faceUpValue = x.arg(1), defenseValue = x.arg(2);
    x.ret(countOccupiedMonsters(x, [&](const FieldCardSlot &slot) {
        return slot.unknown08 == faceUpValue && slot.unknown06 == defenseValue;
    }));
}
void swap_CountMonsterSlotField08(SwapCtx &x) {
    const uint32_t expected = x.arg(1);
    x.ret(countOccupiedMonsters(x, [&](const FieldCardSlot &slot) { return slot.unknown08 == expected; }));
}
void swap_CountMonsterSlotField06(SwapCtx &x) {
    const uint32_t expected = x.arg(1);
    x.ret(countOccupiedMonsters(x, [&](const FieldCardSlot &slot) { return slot.unknown06 == expected; }));
}
SwapReg reg_CountMonsterSlotFields({"libduel_eng.CountMonsterSlotFields", MODULE,
    offsetOf(0x09F4DE28), swap_CountMonsterSlotFields});
SwapReg reg_CountMonsterSlotField08({"libduel_eng.CountMonsterSlotField08", MODULE,
    offsetOf(0x09F4DEA0), swap_CountMonsterSlotField08});
SwapReg reg_CountMonsterSlotField06({"libduel_eng.CountMonsterSlotField06", MODULE,
    offsetOf(0x09F4DF0C), swap_CountMonsterSlotField06});

/* Count nonempty face-down Spell/Trap slots 5..9; exclude field slot 10. */
void swap_CountFaceDownSpellTrapSlots(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0));
    uint32_t count = 0;
    for (uint32_t i = kMonsterSlots; i < kSpellTrapEnd; ++i) {
        const auto &slot = querySlot(x, record, i);
        if (occupied(slot) && !slot.unknown08) ++count;
    }
    x.ret(count);
}
SwapReg reg_CountFaceDownSpellTrapSlots({"libduel_eng.CountFaceDownSpellTrapSlots", MODULE,
    offsetOf(0x09F4F450), swap_CountFaceDownSpellTrapSlots});
} // namespace
