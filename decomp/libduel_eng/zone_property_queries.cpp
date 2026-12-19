/* Counted zone queries. Imported classification/property predicates remain native. */
#include "card_descriptor.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace query_entry {
constexpr uint32_t FindSpellTrapField = offsetOf(0x09F4C188);
constexpr uint32_t FirstHandSpell = offsetOf(0x09F55974);
constexpr uint32_t CountHandClass = offsetOf(0x09F55A04);
constexpr uint32_t CountHandProperty = offsetOf(0x09F55A98);
constexpr uint32_t FindHandProperty = offsetOf(0x09F55B30);
constexpr uint32_t CountHandMonsters = offsetOf(0x09F55BBC);
}
/* Like the Deck variants, the search passes the full property argument. */
void swap_FindHandProperty(SwapCtx &x) { x.ret(findImportedProperty(x, kHandStorage)); }
SwapReg reg_FindHandProperty({"libduel_eng.FindHandImportedProperty", MODULE,
    query_entry::FindHandProperty, swap_FindHandProperty});

/* Scan slots 5..10 inclusive using the effective-ID helper, original player
 * argument, positive signed result, and nonzero slot eligibility halfword. */
void swap_FindSpellTrapOrFieldIndex(SwapCtx &x) {
    const uint32_t player = x.arg(0), target = x.arg(1);
    const uint32_t record = descriptorPlayerRecord(x, player);
    GuestStack frame(x, 32);
    for (uint32_t i = kSpellTrapZoneFirst; i <= static_cast<uint32_t>(kFieldSpellZone); ++i) {
        const uint32_t id = descriptorCall(x, descriptor_fn::EffectiveFieldId, player, i);
        const auto &slot = x.at<FieldCardSlot>(record + (kFieldCardSlots-kDuelPlayerRecords) + i*kFieldCardSlotStride);
        if (static_cast<int32_t>(id) > 0 && slot.unknown08 && id == target) {
            x.ret(i);
            return;
        }
    }
    x.ret(kNoZoneIndex);
}
SwapReg reg_FindSpellTrapOrFieldIndex({"libduel_eng.FindSpellTrapOrFieldIndex", MODULE,
    query_entry::FindSpellTrapField, swap_FindSpellTrapOrFieldIndex});

/* Unlike other hand queries, this skips zero IDs before calling the
 * classifier; it looks specifically for native classification 22. */
void swap_FindFirstHandSpell(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0));
    GuestStack frame(x, 16);
    for (uint32_t i = 0; i < zoneCount(x, record, kHandStorage); ++i) {
        const uint32_t id = descriptorCardId(x, descriptorAddress(record, kHandStorage, i));
        if (id && descriptorCall(x, descriptor_fn::ClassifyId, id) == kSpellClassification) {
            x.ret(i);
            return;
        }
    }
    x.ret(kNoZoneIndex);
}
SwapReg reg_FindFirstHandSpell({"libduel_eng.FindFirstHandSpell", MODULE,
    query_entry::FirstHandSpell, swap_FindFirstHandSpell});

/* All counted descriptors, including ID zero, reach the native predicate.
 * Reload the count each iteration. A category value is not a Boolean. */
void swap_CountHandClassification(SwapCtx &x) {
    const uint32_t category = x.arg(1);
    x.ret(countZoneCards(x, kHandStorage, 32, [&](uint32_t cardId) {
        return descriptorCall(x, descriptor_fn::ClassifyId, cardId) == category;
    }));
}
SwapReg reg_CountHandClassification({"libduel_eng.CountHandClassification", MODULE,
    query_entry::CountHandClass, swap_CountHandClassification});

void swap_CountHandImportedProperty(SwapCtx &x) {
    const uint32_t property = x.arg(1) & 0xFFFFu;
    x.ret(countZoneCards(x, kHandStorage, 32, [&](uint32_t cardId) {
        return descriptorCall(x, descriptor_fn::MatchImportedProperty, cardId, property) != 0;
    }));
}
SwapReg reg_CountHandImportedProperty({"libduel_eng.CountHandImportedProperty", MODULE,
    query_entry::CountHandProperty, swap_CountHandImportedProperty});

void swap_CountHandMonsters(SwapCtx &x) {
    x.ret(countZoneCards(x, kHandStorage, 16, [&](uint32_t cardId) {
        return descriptorCall(x, descriptor_fn::IsMonsterId, cardId) != 0;
    }));
}
SwapReg reg_CountHandMonsters({"libduel_eng.CountHandMonsters", MODULE,
    query_entry::CountHandMonsters, swap_CountHandMonsters});
} // namespace
