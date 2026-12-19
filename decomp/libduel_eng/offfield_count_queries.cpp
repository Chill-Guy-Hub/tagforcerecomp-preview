/* EU counted-zone queries. See docs/tf1effects/OFFFIELD_COUNT_QUERIES.md. */
#include "card_descriptor.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace off_field_fn {
constexpr uint32_t ClassifyKind = 0xFC0F8, ImportedPredicate = 0xFC2D0, ReadLevel = 0xFC100;
}
constexpr uint32_t kDescriptorFlag21 = 1u << 21;

// Capture the requested classification before the first callback.
// The native classifier can overwrite argument registers between entries.
uint32_t countMatchingClass(SwapCtx &x, ZoneStorage zone, uint32_t classifier) {
    const uint32_t requested = x.arg(1);
    return countZoneCards(x, zone, 32, [&](uint32_t cardId) {
        return descriptorCall(x, classifier, cardId) == requested;
    });
}

void swap_CountGraveyardClass(SwapCtx &x) {
    x.ret(countMatchingClass(x, kGraveyardStorage, descriptor_fn::ClassifyId));
}
void swap_CountGraveyardKind(SwapCtx &x) {
    x.ret(countMatchingClass(x, kGraveyardStorage, off_field_fn::ClassifyKind));
}
void swap_CountBanishedClass(SwapCtx &x) {
    x.ret(countMatchingClass(x, kBanishedStorage, descriptor_fn::ClassifyId));
}
void swap_CountGraveyardMonsters(SwapCtx &x) {
    x.ret(countZoneCards(x, kGraveyardStorage, 16, [&](uint32_t cardId) {
        return descriptorCall(x, descriptor_fn::IsMonsterId, cardId) != 0;
    }));
}
void swap_CountGraveyardImportedPredicate(SwapCtx &x) {
    x.ret(countZoneCards(x, kGraveyardStorage, 16, [&](uint32_t cardId) {
        return descriptorCall(x, off_field_fn::ImportedPredicate, cardId) != 0;
    }));
}
void swap_CountHandLevelAtLeast(SwapCtx &x) {
    const auto minimumLevel = static_cast<int32_t>(x.arg(1));
    x.ret(countZoneCards(x, kHandStorage, 32, [&](uint32_t cardId) {
        const auto level = descriptorCall(x, off_field_fn::ReadLevel, cardId);
        return static_cast<int32_t>(level) >= minimumLevel;
    }));
}
SwapReg reg_CountGraveyardClass({"libduel_eng.CountGraveyardClassification", MODULE,
    offsetOf(0x09F4F4BC), swap_CountGraveyardClass});
SwapReg reg_CountGraveyardKind({"libduel_eng.CountGraveyardKind", MODULE,
    offsetOf(0x09F4F550), swap_CountGraveyardKind});
SwapReg reg_CountBanishedClass({"libduel_eng.CountBanishedClassification", MODULE,
    offsetOf(0x09F4F74C), swap_CountBanishedClass});
SwapReg reg_CountGraveyardMonsters({"libduel_eng.CountGraveyardMonsters", MODULE,
    offsetOf(0x09F550CC), swap_CountGraveyardMonsters});
SwapReg reg_CountGraveyardImportedPredicate({"libduel_eng.CountGraveyardImportedPredicate", MODULE,
    offsetOf(0x09F55154), swap_CountGraveyardImportedPredicate});
SwapReg reg_CountHandLevelAtLeast({"libduel_eng.CountHandLevelAtLeast", MODULE,
    offsetOf(0x09F55C44), swap_CountHandLevelAtLeast});

/* a0=player, a1=full property. Reverse search, snapshot initial count;
 * native miss is all ones, not zero. */
void swap_FindLastGraveyardProperty(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), property = x.arg(1);
    GuestStack frame(x, 16);
    for (uint32_t i = zoneCount(x, record, kGraveyardStorage)-1; static_cast<int32_t>(i) >= 0; --i) {
        if (descriptorCall(x, descriptor_fn::MatchImportedProperty,
                descriptorCardId(x, descriptorAddress(record, kGraveyardStorage, i)), property)) {
            x.ret(i);
            return;
        }
    }
    x.ret(kNoZoneIndex);
}
SwapReg reg_FindLastGraveyardProperty({"libduel_eng.FindLastGraveyardImportedProperty", MODULE,
    offsetOf(0x09F54BF0), swap_FindLastGraveyardProperty});

/* a0=player, a1=descriptor pointer. Forward full-word equality;
 * return one-based first match, or zero. */
void swap_FindGraveyardDescriptorOrdinal(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), source = x.arg(1);
    GuestStack frame(x, 16);
    for (uint32_t i = 0; i < zoneCount(x, record, kGraveyardStorage); ++i) {
        if (descriptorCall(x, descriptor_fn::EqualWord, descriptorAddress(record, kGraveyardStorage, i), source)) {
            x.ret(i+1);
            return;
        }
    }
    x.ret(0);
}
SwapReg reg_FindGraveyardDescriptorOrdinal({"libduel_eng.FindGraveyardDescriptorOrdinal", MODULE,
    offsetOf(0x09F54C84), swap_FindGraveyardDescriptorOrdinal});

/* Compare the full requested ID to the descriptor's low thirteen bits.
 * Optional filter excludes raw descriptor bit 21, whose meaning is unresolved. */
uint32_t countGraveyardId(SwapCtx &x, bool excludeFlag21) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), id = x.arg(1);
    const uint32_t count = zoneCount(x, record, kGraveyardStorage);
    uint32_t matches = 0;
    for (uint32_t i = 0; i < count; ++i) {
        const uint32_t word = x.at<uint32_t>(descriptorAddress(record, kGraveyardStorage, i));
        if ((word & kDescriptorIdMask) == id && (!excludeFlag21 || !(word & kDescriptorFlag21))) ++matches;
    }
    return matches;
}
void swap_CountGraveyardId(SwapCtx &x) { x.ret(countGraveyardId(x, false)); }
void swap_CountGraveyardIdWithoutFlag21(SwapCtx &x) { x.ret(countGraveyardId(x, true)); }
SwapReg reg_CountGraveyardId({"libduel_eng.CountGraveyardId", MODULE,
    offsetOf(0x09F54D0C), swap_CountGraveyardId});
SwapReg reg_CountGraveyardIdWithoutFlag21({"libduel_eng.CountGraveyardIdWithoutFlag21", MODULE,
    offsetOf(0x09F54D68), swap_CountGraveyardIdWithoutFlag21});
} // namespace
