/* EU physical-key lookup. Search order and empty-snapshot behavior are native.
 */
#include "card_descriptor.h"
#include <array>
namespace {
using namespace duel_eng;
enum class LocatedZone : uint32_t {
  Hand = 11,
  ExtraDeck = 12,
  Deck = 13,
  Graveyard = 14,
  Banished = 15
};
struct SearchZone {
  ZoneStorage storage;
  LocatedZone coordinate;
};
constexpr std::array<SearchZone, 4> kOffFieldOrder{
    {{kGraveyardStorage, LocatedZone::Graveyard},
     {kBanishedStorage, LocatedZone::Banished},
     {kDeckStorage, LocatedZone::Deck},
     {kExtraDeckStorage, LocatedZone::ExtraDeck}}};
struct BattleLookupEntry {
  DuelCardUidEntry descriptor;
  uint8_t unknown04[16];
};
struct BattleLookupState {
  uint32_t owner[2];
  uint8_t unknown08[20];
  uint32_t position[2];
  uint8_t unknown24[160];
  BattleLookupEntry snapshots[2];
};
static_assert(sizeof(BattleLookupEntry) == 20);
static_assert(offsetof(BattleLookupState, position) == 28 &&
              offsetof(BattleLookupState, snapshots) == 196 &&
              sizeof(BattleLookupState) == 236);
constexpr uint32_t kBattleLookup = offsetOf(kDuelSpecialState);
constexpr uint32_t kFieldDescriptorOffset =
    offsetOf(kFieldCardSlots) - offsetOf(kDuelPlayerRecords);
uint32_t recordsBase(SwapCtx &x) {
  return x.moved(kDuelPlayerRecords, kModuleBase);
}
uint32_t packedCoordinate(uint32_t owner, LocatedZone zone, uint32_t index) {
  return (owner & 255u) | (uint32_t(zone) << 8) | ((index & 65535u) << 16);
}
/** Commit native exit scratch state once, separately from the readable search.
 * No callees observe intermediate registers. Every path has multiplied a
 * masked owner by stride; field hits retain r1=1, later searches leave it zero.
 * Other exit helpers fill the path-dependent registers and r2/r3 result words.
 */
void commonExit(SwapCtx &x, uint32_t owner, bool fieldHit) {
  x.c->r[1] = fieldHit;
  x.c->r[7] = recordsBase(x);
  x.c->r[8] = kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
}
void fieldExit(SwapCtx &x, uint32_t owner, uint32_t index, uint32_t record) {
  commonExit(x, owner, true);
  x.c->r[3] = owner;
  x.c->r[5] = record + index * kFieldCardSlotStride;
  x.c->r[6] = record;
  x.c->r[9] = index;
  x.c->r[10] = owner;
  x.ret(owner | (index << 8));
}
void offFieldExit(SwapCtx &x, uint32_t owner, uint32_t index, uint32_t count,
                  uint32_t record, LocatedZone zone, uint32_t key) {
  commonExit(x, owner, false);
  const auto coordinate = packedCoordinate(owner, zone, index);
  x.c->r[3] = coordinate & 65535u;
  x.c->r[5] = owner;
  x.c->r[6] = record;
  x.c->r[7] = key;
  x.c->r[8] = key & 1u;
  x.c->r[9] = count;
  x.c->r[10] = index;
  x.ret(coordinate);
}
void handExit(SwapCtx &x, uint32_t owner, uint32_t index, uint32_t count,
              uint32_t record) {
  commonExit(x, owner, false);
  const auto coordinate = packedCoordinate(owner, LocatedZone::Hand, index);
  x.c->r[3] = coordinate & 65535u;
  x.c->r[5] = count;
  x.c->r[6] = record;
  x.c->r[9] = index;
  x.c->r[10] = owner;
  x.ret(coordinate);
}
/** Both battle exits follow the complete two-owner Hand scan. Native HI/LO
 * therefore retain owner1*stride, and r9 retains that owner's cached Hand
 * count. A hit replaces r4 with the full saved owner word; its coordinate uses
 * only the low bytes of saved owner/position and index FFFF. A miss retains
 * input r4. */
void battleExit(SwapCtx &x, const BattleLookupState &battle, uint32_t index,
                uint32_t lastHandCount) {
  commonExit(x, 1, false);
  x.c->r[5] = x.addr(kBattleLookup);
  x.c->r[6] = index;
  x.c->r[9] = lastHandCount;
  x.c->r[10] = 2;
  if (index == 2) {
    x.c->r[3] = (battle.snapshots[1].descriptor.uidLowSource >> 5) & 1u;
    return x.ret(kNoPhysicalCoordinate);
  }
  x.c->r[4] = battle.owner[index];
  x.c->r[3] =
      (battle.owner[index] & 255u) | ((battle.position[index] & 255u) << 8);
  x.ret(0xFFFF0000u | x.c->r[3]);
}
/** Locate a full nine-bit physical key, not a printed card ID or context
 * serial. Compare the full input word with each decoded key; do not mask the
 * input. Search both players'11 field slots first, rejecting only field IDs
 * zero. Then, per player, search Graveyard/Banished/Deck/Extra Deck in that
 * order; search both Hands only afterwards, and finally two saved battle
 * descriptors. Counted arrays and snapshots do not add a card-ID nonzero test.
 * In particular an empty battle descriptor may match key zero. First match
 * wins, including duplicate keys across owners/zones. Return packed coordinates
 * or0x1000 on miss. The leaf has no calls, stack frame or memory writes. Exit
 * helpers preserve native scratch/HI/LO without using guest registers as C++
 * loop counters. */
void locatePhysicalCardKey(SwapCtx &x) {
  const auto key = x.arg(0);
  for (uint32_t owner = 0; owner < 2; ++owner) {
    const auto record = descriptorPlayerRecord(x, owner);
    for (uint32_t slot = 0; slot < uint32_t(kFieldZoneCount); ++slot) {
      const auto address =
          record + kFieldDescriptorOffset + slot * kFieldCardSlotStride;
      if (descriptorCardId(x, address) &&
          descriptorPhysicalKey(x, address) == key)
        return fieldExit(x, owner, slot, record);
    }
  }
  for (uint32_t owner = 0; owner < 2; ++owner) {
    const auto record = descriptorPlayerRecord(x, owner);
    for (const auto &zone : kOffFieldOrder) {
      const auto count = zoneCount(x, record, zone.storage);
      for (uint32_t index = 0; index < count; ++index)
        if (descriptorPhysicalKey(
                x, descriptorAddress(record, zone.storage, index)) == key)
          return offFieldExit(x, owner, index, count, record, zone.coordinate,
                              key);
    }
  }
  uint32_t lastHandCount = 0;
  for (uint32_t owner = 0; owner < 2; ++owner) {
    const auto record = descriptorPlayerRecord(x, owner);
    lastHandCount = zoneCount(x, record, kHandStorage);
    for (uint32_t index = 0; index < lastHandCount; ++index)
      if (descriptorPhysicalKey(
              x, descriptorAddress(record, kHandStorage, index)) == key)
        return handExit(x, owner, index, lastHandCount, record);
  }
  const auto &battle = x.at<BattleLookupState>(x.addr(kBattleLookup));
  for (uint32_t index = 0; index < 2; ++index)
    if (decodeDuelCardUid(battle.snapshots[index].descriptor) == key)
      return battleExit(x, battle, index, lastHandCount);
  battleExit(x, battle, 2, lastHandCount);
}
SwapReg reg({"libduel_eng.LocatePhysicalCardKey", "libduel_eng",
             offsetOf(0x09F4A214), locatePhysicalCardKey, true});
} // namespace
