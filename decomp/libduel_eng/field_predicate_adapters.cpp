/* EU small field and target predicates; preserve raw IDs and signed tests. */
#include "effect_context.h"

namespace {


constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kCountZoneEffect = 0xDADC0, kCountOtherActive = 0xE0C90;
constexpr uint32_t kPhaseGate = 0xD84A0, kReadTarget = 0xA30AC;
constexpr uint32_t kEffectiveId = 0xDF3F0, kImportedProperty = 0xFC148;
constexpr uint32_t kCanPickMonster = 0xE2BB0, kFirstMonster = 0xE2D00;
constexpr uint32_t kCurrentCardId = 0x110450;
constexpr uint32_t kSlotImmunity = 0xE7C30, kReferenceImmunity = 0xE7EA4;

void swap_NoZoneEffect1A1B(SwapCtx &x) {
    GuestStack frame(x, 16);
    x.ret(duel_eng::callWithThreeArguments(x, kCountZoneEffect, x.arg(0), 11, 0x1A1B) == 0);
}
SwapReg reg_NoZoneEffect1A1B({"libduel_eng.NoZoneEffect1A1B", MODULE, 0xD82B4, swap_NoZoneEffect1A1B});
void swap_CheckPhaseWithout13FF(SwapCtx &x) {
    const uint32_t player = x.arg(0);
    GuestStack frame(x, 16);
    if (duel_eng::callWithThreeArguments(x, kCountOtherActive, player, 0x13FF, 0xFFFFFFFFu)) x.ret(0);
    else x.ret(duel_eng::callWithThreeArguments(x, kPhaseGate, player, x.arg(1), x.arg(2)));
}
SwapReg reg_CheckPhaseWithout13FF({"libduel_eng.CheckPhaseWithout13FF", MODULE, 0xD8574, swap_CheckPhaseWithout13FF});
/* Only request byte +6 equal to 1 enables the target query. */
void swap_IsActionTargetMonster(SwapCtx &x) {
    const uint32_t address = x.arg(0);
    GuestStack frame(x, 16);
    if (x.at<uint8_t>(address+6) != 1) { x.ret(0); return; }
    x.ret(1);
    x.ret(((duel_eng::callWithThreeArguments(x, kReadTarget, address, 0, x.arg(2)) >> 8) & 0xFFu) < 5);
}
SwapReg reg_IsActionTargetMonster({"libduel_eng.IsActionTargetMonster", MODULE, 0xDE374, swap_IsActionTargetMonster});

/* Accumulator callback: for code 0x1130, write the signed minimum of
 * the old word and the unsigned halfword value. Return zero in every case. */
void swap_AccumulateEffect1130Minimum(SwapCtx &x) {
    const uint32_t entry = x.arg(0), accumulator = x.arg(1);
    if (x.at<uint16_t>(entry) == 0x1130) {
        const uint32_t value = x.at<uint16_t>(entry+4);
        auto &old = x.at<uint32_t>(accumulator);
        if (static_cast<int32_t>(old) >= static_cast<int32_t>(value)) old = value;
    }
    x.ret(0);
}
SwapReg reg_AccumulateEffect1130Minimum({"libduel_eng.AccumulateEffect1130Minimum", MODULE, 0xDF294, swap_AccumulateEffect1130Minimum});
void swap_MatchEffectiveFieldProperty(SwapCtx &x) {
    const uint32_t property = x.arg(2);
    GuestStack frame(x, 16);
    const uint32_t id = duel_eng::callWithThreeArguments(x, kEffectiveId, x.arg(0), x.arg(1), property);
    x.ret(duel_eng::callWithThreeArguments(x, kImportedProperty, id, property, x.arg(2)));
}
SwapReg reg_MatchEffectiveFieldProperty({"libduel_eng.MatchEffectiveFieldProperty", MODULE, 0xDF5F4, swap_MatchEffectiveFieldProperty});
void swap_PickAllowedMonsterZone(SwapCtx &x) {
    const uint32_t player = x.arg(0);
    GuestStack frame(x, 16);
    if (!duel_eng::callWithThreeArguments(x, kCanPickMonster, player, x.arg(1), x.arg(2))) x.ret(0xFFFFFFFFu);
    else x.ret(duel_eng::callWithThreeArguments(x, kFirstMonster, player, x.arg(1), x.arg(2)));
}
SwapReg reg_PickAllowedMonsterZone({"libduel_eng.PickAllowedMonsterZone", MODULE, 0xE2CCC, swap_PickAllowedMonsterZone});
/* Specific native substitution: query 0x10F4 also matches current 0x150B. */
void swap_MatchCurrentCardId(SwapCtx &x) {
    const uint32_t current = x.at<uint32_t>(x.addr(kCurrentCardId)), requested = x.arg(0);
    x.ret(current == requested || (requested == 0x10F4 && current == 0x150B));
}
SwapReg reg_MatchCurrentCardId({"libduel_eng.MatchCurrentCardId", MODULE, 0xE411C, swap_MatchCurrentCardId});
/* The AND is followed by signed >0, not a generic nonzero predicate. */
template<uint32_t Fn> void immunityPredicate(SwapCtx &x) {
    const uint32_t mask = x.arg(2)+1;
    GuestStack frame(x, 16);
    const uint32_t result = duel_eng::callWithThreeArguments(x, Fn, x.arg(0), x.arg(1), x.arg(2));
    x.ret(static_cast<int32_t>(result & mask) > 0);
}
SwapReg reg_CheckSlotImmunity({"libduel_eng.CheckSlotImmunityMask", MODULE, 0xE7E74, immunityPredicate<kSlotImmunity>});
SwapReg reg_CheckReferenceImmunity({"libduel_eng.CheckReferenceImmunityMask", MODULE, 0xE7FA8, immunityPredicate<kReferenceImmunity>});
/* Packed 0x18D9 entry: kind <6, low12 matches requested word, high nibble
 * becomes the output word. A later matching callback may overwrite it. */
void swap_ReadPackedLevelModifier(SwapCtx &x) {
    const uint32_t entry = x.arg(0), output = x.arg(1);
    if ((x.at<uint8_t>(entry+2) & 0xFu) < 6 && x.at<uint16_t>(entry) == 0x18D9) {
        const uint32_t value = x.at<uint16_t>(entry+4);
        if ((value & 0xFFFu) == x.at<uint32_t>(output)) x.at<uint32_t>(output+4) = value >> 12;
    }
    x.ret(0);
}
SwapReg reg_ReadPackedLevelModifier({"libduel_eng.ReadPackedLevelModifier", MODULE, 0xE9FCC, swap_ReadPackedLevelModifier});
} // namespace
