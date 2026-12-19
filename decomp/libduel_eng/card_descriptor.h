/* Native EU four-byte card descriptors and counted player-zone storage.
 * These are guest records, not host-owned card objects. */
#pragma once
#include "duel_data.h"

namespace duel_eng {
namespace descriptor_fn {
constexpr uint32_t CopyWord = 0xDE644;
constexpr uint32_t SwapWord = offsetOf(0x09F49E50);
constexpr uint32_t EqualWord = 0xDE664;
constexpr uint32_t LocatePhysicalKey = 0xDEA14;
constexpr uint32_t ResolveCoordinate = 0xD761C;
constexpr uint32_t ClassifyId = 0xFC0F0;
constexpr uint32_t MatchImportedProperty = 0xFC148;
constexpr uint32_t IsMonsterId = 0xFC150;
constexpr uint32_t DescriptorCategoryGate = 0xFC1D8;
constexpr uint32_t BoundedRandom = 0x478B8;
constexpr uint32_t EffectiveFieldId = offsetOf(0x09F4ABF0);
constexpr uint32_t DeleteGraveyardIndex = offsetOf(0x09F54878);
}
constexpr uint32_t kDescriptorIdMask = 0x1FFF;
constexpr uint32_t kNoZoneIndex = 0xFFFFFFFFu;
constexpr uint32_t kNoPhysicalCoordinate = 0x1000;
constexpr uint32_t kDescriptorFlag14 = 0x4000;
constexpr uint32_t kSpellClassification = 22;
constexpr uint32_t kBanishedMetadataOffset = 0xDF0;
constexpr uint32_t kSerialCounterOffset = 4;
constexpr uint32_t kSerialRestartOffset = 8;
constexpr uint32_t kSerialCounterLimit = 256;

struct ZoneStorage {
    uint32_t countOffset;
    uint32_t entriesOffset;
};
constexpr ZoneStorage kHandStorage{kRecordHandCount, kRecordHandUidEntries};
constexpr ZoneStorage kDeckStorage{kRecordDeckCount, kRecordDeckUidEntries};
constexpr ZoneStorage kExtraDeckStorage{kRecordExtraDeckCount, kRecordExtraDeckUidEntries};
constexpr ZoneStorage kGraveyardStorage{kRecordGraveyardCount, kRecordGraveyardUidEntries};
constexpr ZoneStorage kBanishedStorage{kRecordCount1C, kRecordZoneFUidEntries};

inline uint32_t descriptorPlayerRecord(SwapCtx &x, uint32_t player) {
    return x.moved(kDuelPlayerRecords, kModuleBase) + (player & 1u) * kPlayerRecordStride;
}
inline uint32_t &zoneCount(SwapCtx &x, uint32_t record, ZoneStorage zone) {
    return x.at<uint32_t>(record + zone.countOffset);
}
inline uint32_t descriptorAddress(uint32_t record, ZoneStorage zone, uint32_t index) {
    return record + zone.entriesOffset + index * sizeof(DuelCardUidEntry);
}
inline uint32_t descriptorCardId(SwapCtx &x, uint32_t address) {
    return x.at<uint16_t>(address) & kDescriptorIdMask;
}
inline uint32_t descriptorPhysicalKey(SwapCtx &x, uint32_t address) {
    return decodeDuelCardUid(x.at<DuelCardUidEntry>(address));
}
/* Retain the unspecified native argument registers at each helper call. */
inline uint32_t descriptorCall(SwapCtx &x, uint32_t fn, uint32_t a0, uint32_t a1) {
    return x.callLocal(fn, a0, a1, x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7));
}
inline uint32_t descriptorCall(SwapCtx &x, uint32_t fn, uint32_t a0) {
    return descriptorCall(x, fn, a0, x.arg(1));
}
/* Copy/SwapWord leave r2 unchanged in the original. The caller must seed
 * the incidental r2 where native instructions compute it before a call. */
inline void copyDescriptor(SwapCtx &x, uint32_t destination, uint32_t source, uint32_t nativeR2) {
    x.ret(nativeR2);
    descriptorCall(x, descriptor_fn::CopyWord, destination, source);
}
inline void swapDescriptor(SwapCtx &x, uint32_t first, uint32_t second, uint32_t nativeR2) {
    x.ret(nativeR2);
    descriptorCall(x, descriptor_fn::SwapWord, first, second);
}
// Count entries rather than occupied field slots. ID zero still reaches
// the predicate. A native callback can resize the zone during the scan.
template <typename Matches>
inline uint32_t countZoneCards(SwapCtx &x, ZoneStorage zone, uint32_t frameBytes, Matches matches) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0));
    GuestStack frame(x, frameBytes);
    uint32_t count = 0;
    for (uint32_t index = 0; index < zoneCount(x, record, zone); ++index) {
        const uint32_t address = descriptorAddress(record, zone, index);
        if (matches(descriptorCardId(x, address)))
            ++count;
    }
    return count;
}

inline uint32_t findImportedProperty(SwapCtx &x, ZoneStorage zone) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), property = x.arg(1);
    GuestStack frame(x, 16);
    for (uint32_t i = 0; i < zoneCount(x, record, zone); ++i) {
        if (descriptorCall(x, descriptor_fn::MatchImportedProperty,
                descriptorCardId(x, descriptorAddress(record, zone, i)), property))
            return i;
    }
    return kNoZoneIndex;
}
} // namespace duel_eng
