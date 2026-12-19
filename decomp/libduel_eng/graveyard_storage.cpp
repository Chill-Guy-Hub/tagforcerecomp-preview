/* Graveyard removal and physical-reference rotations. Keep native scratch
 * slots and the banished sidecar in their original order. */
#include "card_descriptor.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace grave_entry {
constexpr uint32_t DeleteIndex = offsetOf(0x09F54878);
constexpr uint32_t DeleteDescriptor = offsetOf(0x09F54918);
constexpr uint32_t RotateGraveyard = offsetOf(0x09F549C0);
constexpr uint32_t RotateBanished = offsetOf(0x09F54AB4);
}
// Delete shifts up to the new count. Rotation keeps the count and
// consumes the scratch entry immediately after the last live descriptor.
void shiftGraveyardLeft(SwapCtx &x, uint32_t record, uint32_t firstIndex) {
    for (uint32_t destination = firstIndex; destination < zoneCount(x, record, kGraveyardStorage); ++destination) {
        const uint32_t source = destination + 1;
        copyDescriptor(x, descriptorAddress(record, kGraveyardStorage, destination),
                       descriptorAddress(record, kGraveyardStorage, source), record + source * 4u);
    }
}

/* a0=player, a1=unsigned index. Decrement count before shifting the tail.
 * An out-of-range index returns zero and leaves the array unchanged. */
void swap_DeleteGraveyardIndex(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), index = x.arg(1);
    GuestStack frame(x, 16);
    auto &count = zoneCount(x, record, kGraveyardStorage);
    if (index >= count) {
        x.ret(0);
        return;
    }
    --count;
    shiftGraveyardLeft(x, record, index);
    x.ret(1);
}
SwapReg reg_DeleteGraveyardIndex({"libduel_eng.DeleteGraveyardIndex", MODULE,
    grave_entry::DeleteIndex, swap_DeleteGraveyardIndex});

/* Reverse search by full descriptor equality (not just printed ID or UID).
 * Forward the delete result and preserve its hook boundary. */
void swap_DeleteGraveyardDescriptor(SwapCtx &x) {
    const uint32_t player = x.arg(0), source = x.arg(1);
    const uint32_t record = descriptorPlayerRecord(x, player);
    GuestStack frame(x, 32);
    for (uint32_t i = zoneCount(x, record, kGraveyardStorage)-1; static_cast<int32_t>(i) >= 0; --i) {
        if (descriptorCall(x, descriptor_fn::EqualWord,
                descriptorAddress(record, kGraveyardStorage, i), source)) {
            x.ret(descriptorCall(x, descriptor_fn::DeleteGraveyardIndex, player, i));
            return;
        }
    }
    x.ret(0);
}
SwapReg reg_DeleteGraveyardDescriptor({"libduel_eng.DeleteGraveyardDescriptor", MODULE,
    grave_entry::DeleteDescriptor, swap_DeleteGraveyardDescriptor});

/* These rotations search backward by full nine-bit physical reference,
 * compared with low16 of the request. Count does not change. Native uses
 * index=count as scratch; it does not clear the uncounted tail. */
uint32_t reversePhysicalIndex(SwapCtx &x, uint32_t record, ZoneStorage zone, uint32_t count, uint32_t key) {
    for (uint32_t i = count-1; static_cast<int32_t>(i) >= 0; --i)
        if (descriptorPhysicalKey(x, descriptorAddress(record, zone, i)) == key)
            return i;
    return kNoZoneIndex;
}
void swap_RotateGraveyardReferenceToEnd(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), key = x.arg(1) & 0xFFFFu;
    GuestStack frame(x, 16);
    const uint32_t count = zoneCount(x, record, kGraveyardStorage);
    const uint32_t index = reversePhysicalIndex(x, record, kGraveyardStorage, count, key);
    if (index == kNoZoneIndex) return;
    x.c->r[6] = key;
    x.c->r[7] = record;
    swapDescriptor(x, descriptorAddress(record, kGraveyardStorage, index),
        descriptorAddress(record, kGraveyardStorage, count), record + count*4);
    shiftGraveyardLeft(x, record, index);
}
SwapReg reg_RotateGraveyardReferenceToEnd({"libduel_eng.RotateGraveyardReferenceToEnd", MODULE,
    grave_entry::RotateGraveyard, swap_RotateGraveyardReferenceToEnd});

/* Banished rotation copies (rather than swaps) the selected descriptor to
 * scratch and moves its parallel 16-bit metadata. Reload count after call. */
void swap_RotateBanishedReferenceToEnd(SwapCtx &x) {
    const uint32_t record = descriptorPlayerRecord(x, x.arg(0)), key = x.arg(1) & 0xFFFFu;
    GuestStack frame(x, 16);
    const uint32_t count = zoneCount(x, record, kBanishedStorage);
    const uint32_t index = reversePhysicalIndex(x, record, kBanishedStorage, count, key);
    if (index == kNoZoneIndex) return;
    x.c->r[6] = key;
    x.c->r[7] = record;
    copyDescriptor(x, descriptorAddress(record, kBanishedStorage, count),
        descriptorAddress(record, kBanishedStorage, index), record + index*4);
    const uint32_t metadata = record + kBanishedMetadataOffset;
    x.at<uint16_t>(metadata + zoneCount(x, record, kBanishedStorage)*2) = x.at<uint16_t>(metadata + index*2);
    for (uint32_t i = index; i < zoneCount(x, record, kBanishedStorage); ++i) {
        copyDescriptor(x, descriptorAddress(record, kBanishedStorage, i),
            descriptorAddress(record, kBanishedStorage, i+1), record + (i+1)*4);
        x.at<uint16_t>(metadata + i*2) = x.at<uint16_t>(metadata + (i+1)*2);
    }
}
SwapReg reg_RotateBanishedReferenceToEnd({"libduel_eng.RotateBanishedReferenceToEnd", MODULE,
    grave_entry::RotateBanished, swap_RotateBanishedReferenceToEnd});
} // namespace
