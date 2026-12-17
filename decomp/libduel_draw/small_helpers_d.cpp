/* libduel_draw: more thin wrappers over libduel_eng exports. Most translate a screen side into the engine player (through
 * kSideToDuelPlayer) and hand every other argument register on unchanged, like the wrappers in helpers.cpp. */
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

/* Engine player (0 or 1) -> screen side. The word right after the two words of kSideToDuelPlayer; only its low byte is read. (guess:
 * the inverse of kSideToDuelPlayer) */
constexpr uint32_t kEnginePlayerToSideTable = 0x09E6B6B0;

/* What the engine's field-UID search returns: low byte the engine player, next byte the slot; negative when the UID is not on the field. */
constexpr uint32_t kPackedPlayerMask = 0xFFu;
constexpr uint32_t kPackedSlotShift = 8;
constexpr uint32_t kPackedSlotMask = 0xFFu;
constexpr uint32_t kPackedResultMask = 0xFFFFu;

/* libduel_eng exports used only here (names are what the exporting function returns or does). */
namespace eng_more {
constexpr uint32_t GetExtraDeckCount = 0x739BD340;          /* (player): extra-deck card count of the player's record */
constexpr uint32_t GetFieldSlotUid = 0x4465C2D2;            /* (player, slot): UID of the card in a field slot */
constexpr uint32_t GetZoneFaceUp = 0x284BC030;              /* (player, zone): the zone's face-up halfword */
constexpr uint32_t GetZoneDefense = 0x7D3DB7D3;             /* (player, zone): the zone's defence-position halfword */
constexpr uint32_t GetZoneLink = 0x83DF7D79;                /* (player, zone): the zone's word at +0x0C */
constexpr uint32_t Unknown70f7713b = 0x70F7713B;            /* (player): a per-player word picked from the duel series record; when positive
                                                               the engine returns word / 30 + 1 (guess: a time or score unit) */
constexpr uint32_t GetCardCommands = 0xE5F090D9;            /* (player, zone, index): the command bits a card offers (bit 3 Activate, 0x800 OK
                                                               in a selection) */
constexpr uint32_t BeginCardCommandQuery = 0xF51DDF37;      /* (player, zone, index, a3): stores the card the command query is about and
                                                               marks the query active (guess) */
constexpr uint32_t GetCardCommandQueryMode = 0xE32C01D3;    /* (): the query mode while a command query is active, else 0 (guess) */
constexpr uint32_t CalculateFieldCardStatistics = 0x22CC13E9; /* (player, slot, output, ...): fills an output block with the card's statistics */
constexpr uint32_t FindFieldUid = 0x2A33E68D;               /* (uid): (slot << 8) | player of the field card with this UID, or -1 */
constexpr uint32_t GetFieldCardUnknown0CHalf = 0x0271F734;  /* (player, slot): low halfword at +0x0C of the field slot, 0 when the card fails
                                                               the engine's card checks (guess) */
constexpr uint32_t GetEffectMinimum4400 = 0x95190845;       /* (player, slot): smallest value of the slot's effect entries of kind 4400, 0 when
                                                               there is none (guess) */
constexpr uint32_t GetFieldCardUnknown0C = 0x1EE11568;      /* (player, slot): the slot's word at +0x0C, 0 when the card is rejected */
constexpr uint32_t GetFieldCardUnknown0CChecked = 0xC8124197; /* (player, slot): the slot's word at +0x0C, 0 when an ehsys check on the card fails (guess) */
constexpr uint32_t GetEffectiveFieldCardId = 0xEA6BA0BA;    /* (player, slot): card id after the field's name-changing effects */
constexpr uint32_t GetZoneEntryCardId = 0xF17833FE;         /* (player, zone, index): card id of a field slot or of an entry of a list zone */
constexpr uint32_t GetZoneEntryUnknown06 = 0x5030A806;      /* (player, zone, index): halfword at +0x06 of a field slot, 0 for list zones */
constexpr uint32_t GetZoneEntryUnknown08 = 0xFCC05B20;      /* (player, zone, index): halfword at +0x08 of a field slot; list zones answer
                                                               from other state (guess) */
constexpr uint32_t GetZoneEntryUid = 0x5A3EC223;            /* (player, zone, index): UID of a field slot or of an entry of a list zone */
constexpr uint32_t UnknownE609e435 = 0xE609E435;            /* (player, slot, ...): field-card action, meaning not mapped */
constexpr uint32_t UnknownC34d3db7 = 0xC34D3DB7;            /* (player, slot, ...): field-card action, meaning not mapped */
}  // namespace eng_more

/* The engine player index behind a screen side (0 or 1). */
uint32_t enginePlayerOfSide(SwapCtx &x, int32_t side) {
    return x.at<uint32_t>(kSideToDuelPlayer + (uint32_t)side * 4u);
}

/* The original replaces only r4 (screen side -> engine player) and jumps to the import stub, so r5..r11 reach the engine as the caller
 * left them; pass them all on. */
uint32_t forwardForSide(SwapCtx &x, uint32_t nid) {
    const uint32_t player = enginePlayerOfSide(x, (int32_t)x.arg(0));
    const uint32_t a1 = x.arg(1), a2 = x.arg(2), a3 = x.arg(3), a4 = x.arg(4), a5 = x.arg(5), a6 = x.arg(6), a7 = x.arg(7);
    return x.callNid(nid, player, a1, a2, a3, a4, a5, a6, a7);
}
template <uint32_t Nid> void swapForSide(SwapCtx &x) { x.ret(forwardForSide(x, Nid)); }

/* FUN_09a7669c(): a bare jump to the engine's query-mode getter. */
void swap_GetCardCommandQueryMode(SwapCtx &x) { x.ret(x.callNidKeepRegs(eng_more::GetCardCommandQueryMode)); }

/* FUN_09a766c4(uid): where a UID is on the field, as (slot << 8) | screen side; the engine's negative "not found" is returned as is. */
void swap_FindFieldUidSideSlot(SwapCtx &x) {
    const uint32_t found = x.callNidKeepRegs(eng_more::FindFieldUid);   /* the UID is still in r4 */
    if ((int32_t)found < 0) { x.ret(found); return; }
    const uint32_t player = found & kPackedPlayerMask;
    const uint32_t slot = (found >> kPackedSlotShift) & kPackedSlotMask;
    const uint32_t side = x.at<uint8_t>(kEnginePlayerToSideTable + player * 4u);
    x.ret(((slot << kPackedSlotShift) | side) & kPackedResultMask);
}

/* FUN_09a764fc(side) */
SwapReg reg_GetSideExtraDeckCount({"libduel_draw.GetSideExtraDeckCount", MODULE, offsetOf(0x09A764FC), swapForSide<eng_more::GetExtraDeckCount>, true});
/* FUN_09a76544(side, slot) */
SwapReg reg_GetSideFieldSlotUid({"libduel_draw.GetSideFieldSlotUid", MODULE, offsetOf(0x09A76544), swapForSide<eng_more::GetFieldSlotUid>, true});
/* FUN_09a7655c / 09a76574 / 09a7658c(side, zone) */
SwapReg reg_GetSideZoneFaceUp({"libduel_draw.GetSideZoneFaceUp", MODULE, offsetOf(0x09A7655C), swapForSide<eng_more::GetZoneFaceUp>, true});
SwapReg reg_GetSideZoneDefense({"libduel_draw.GetSideZoneDefense", MODULE, offsetOf(0x09A76574), swapForSide<eng_more::GetZoneDefense>, true});
SwapReg reg_GetSideZoneLink({"libduel_draw.GetSideZoneLink", MODULE, offsetOf(0x09A7658C), swapForSide<eng_more::GetZoneLink>, true});
/* FUN_09a76600(side) */
SwapReg reg_GetSideValue70f7713b({"libduel_draw.GetSideValue70f7713b", MODULE, offsetOf(0x09A76600), swapForSide<eng_more::Unknown70f7713b>});
/* FUN_09a7665c(side, zone, index) */
SwapReg reg_GetSideCardCommands({"libduel_draw.GetSideCardCommands", MODULE, offsetOf(0x09A7665C), swapForSide<eng_more::GetCardCommands>});
/* FUN_09a76674(side, zone, index, a3) */
SwapReg reg_BeginSideCardCommandQuery({"libduel_draw.BeginSideCardCommandQuery", MODULE, offsetOf(0x09A76674), swapForSide<eng_more::BeginCardCommandQuery>});
SwapReg reg_GetCardCommandQueryMode({"libduel_draw.GetCardCommandQueryMode", MODULE, offsetOf(0x09A7669C), swap_GetCardCommandQueryMode, true});
/* FUN_09a766ac(side, slot, output, ...): writes the engine's output block. */
SwapReg reg_CalculateSideFieldCardStatistics({"libduel_draw.CalculateSideFieldCardStatistics", MODULE, offsetOf(0x09A766AC), swapForSide<eng_more::CalculateFieldCardStatistics>});
SwapReg reg_FindFieldUidSideSlot({"libduel_draw.FindFieldUidSideSlot", MODULE, offsetOf(0x09A766C4), swap_FindFieldUidSideSlot, true});
/* FUN_09a76748 / 09a76760 / 09a76778 / 09a76790 / 09a767f0(side, slot) */
SwapReg reg_GetSideFieldCardUnknown0CHalf({"libduel_draw.GetSideFieldCardUnknown0CHalf", MODULE, offsetOf(0x09A76748), swapForSide<eng_more::GetFieldCardUnknown0CHalf>});
SwapReg reg_GetSideEffectMinimum4400({"libduel_draw.GetSideEffectMinimum4400", MODULE, offsetOf(0x09A76760), swapForSide<eng_more::GetEffectMinimum4400>, true});
SwapReg reg_GetSideFieldCardUnknown0C({"libduel_draw.GetSideFieldCardUnknown0C", MODULE, offsetOf(0x09A76778), swapForSide<eng_more::GetFieldCardUnknown0C>});
SwapReg reg_GetSideFieldCardUnknown0CChecked({"libduel_draw.GetSideFieldCardUnknown0CChecked", MODULE, offsetOf(0x09A76790), swapForSide<eng_more::GetFieldCardUnknown0CChecked>});
SwapReg reg_GetSideEffectiveFieldCardId({"libduel_draw.GetSideEffectiveFieldCardId", MODULE, offsetOf(0x09A767F0), swapForSide<eng_more::GetEffectiveFieldCardId>, true});
/* FUN_09a76820 / 09a76838 / 09a76850 / 09a76880(side, zone, index) */
SwapReg reg_GetSideZoneEntryCardId({"libduel_draw.GetSideZoneEntryCardId", MODULE, offsetOf(0x09A76820), swapForSide<eng_more::GetZoneEntryCardId>, true});
SwapReg reg_GetSideZoneEntryUnknown06({"libduel_draw.GetSideZoneEntryUnknown06", MODULE, offsetOf(0x09A76838), swapForSide<eng_more::GetZoneEntryUnknown06>, true});
SwapReg reg_GetSideZoneEntryUnknown08({"libduel_draw.GetSideZoneEntryUnknown08", MODULE, offsetOf(0x09A76850), swapForSide<eng_more::GetZoneEntryUnknown08>});
SwapReg reg_GetSideZoneEntryUid({"libduel_draw.GetSideZoneEntryUid", MODULE, offsetOf(0x09A76880), swapForSide<eng_more::GetZoneEntryUid>, true});
/* FUN_09a769a4 / 09a769bc(side, slot, ...): engine field-card actions (they change duel state). */
SwapReg reg_SideEngineActionE609e435({"libduel_draw.SideEngineActionE609e435", MODULE, offsetOf(0x09A769A4), swapForSide<eng_more::UnknownE609e435>});
SwapReg reg_SideEngineActionC34d3db7({"libduel_draw.SideEngineActionC34d3db7", MODULE, offsetOf(0x09A769BC), swapForSide<eng_more::UnknownC34d3db7>});
}  // namespace
