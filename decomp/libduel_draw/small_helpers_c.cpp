/* libduel_draw: a third group of small helpers of the duel screen: clearing a few state blocks, a centred window, a vector tween step,
 * a camera-slot copy, the UI flags of the duel, the help scene's closing fade, sorting the voice tables, a card list's names and sort
 * order, the screen-side mapping and two card counts of the player behind a screen side. Engine calls in ../common/ehsys.h; the NIDs
 * that have no name there yet are in nid_more below (move them to ehsys.h / draw_data.h later). */
#include "../common/swap.h"
#include "../common/ehsys.h"
#include "draw_data.h"

#include <stddef.h>

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;
namespace nid = ehsys::nid;

/* Engine functions this file calls that have no name in ehsys.h / draw_data.h yet. */
namespace nid_more {
constexpr uint32_t LerpVector4 = 0x7BCB8905;    /* (guess) (out, from, to; t in f12) out = from + (to - from) * t on four floats; returns out */
constexpr uint32_t GetMatrixMode = 0x7ABC8184;  /* (guess) the GE matrix stack MatrixMode last selected */
constexpr uint32_t CardSortKey = 0xF7C9E0B0;    /* (guess) (card id) a 16-bit value of the card's table entry, used to order card lists */
}
/* Exports of libduel_eng (player index 0/1). */
namespace eng_more {
constexpr uint32_t GetHandCount = 0x989FFE12;   /* (player) cards in hand: player record +0x0C (libduel_eng swap GetHandCount) */
constexpr uint32_t GetDeckCount = 0xD8A1FE8B;   /* (player) cards in the deck: player record +0x10 (libduel_eng swap GetDeckCount) */
}

/* ---- A record of two values and six handlers (filled by InitHandlerRecord) ---- */
struct HandlerRecord {          /* 52 bytes; the handlers are functions of this module */
    uint32_t unknown00;         /* first argument */
    uint32_t unknown04;         /* second argument */
    uint8_t unknown08[12];
    uint32_t unknown14;         /* handler */
    uint32_t unknown18;         /* handler */
    uint8_t unknown1C[4];
    uint32_t unknown20;         /* handler */
    uint32_t unknown24;         /* handler that only returns 0 */
    uint32_t unknown28;         /* handler that only returns 0 */
    uint32_t unknown2C;         /* handler */
    uint8_t unknown30[4];
};
static_assert(sizeof(HandlerRecord) == 52, "HandlerRecord size");
static_assert(offsetof(HandlerRecord, unknown2C) == 0x2C, "HandlerRecord layout");
constexpr uint32_t kHandler14 = 0x09A3923C;
constexpr uint32_t kHandler18 = 0x09A39294;
constexpr uint32_t kHandler20 = 0x09A39494;
constexpr uint32_t kReturnZeroHandlerA = 0x09A39784;
constexpr uint32_t kReturnZeroHandlerB = 0x09A3978C;
constexpr uint32_t kHandler2C = 0x09A393E8;

/* FUN_09a391a4(a, b, record): clears the 52-byte record, stores a and b in its first two words and fills in its six handlers. r2 is the
 * engine memset's answer. */
void swap_InitHandlerRecord(SwapCtx &x) {
    const uint32_t a = x.arg(0), b = x.arg(1), recordAddress = x.arg(2);
    const uint32_t r2 = x.callNid(nid::MemSet, recordAddress, 0, sizeof(HandlerRecord));
    HandlerRecord &record = x.at<HandlerRecord>(recordAddress);
    record.unknown00 = a;
    record.unknown04 = b;
    record.unknown2C = x.addr(offsetOf(kHandler2C));
    record.unknown24 = x.addr(offsetOf(kReturnZeroHandlerA));
    record.unknown28 = x.addr(offsetOf(kReturnZeroHandlerB));
    record.unknown18 = x.addr(offsetOf(kHandler18));
    record.unknown14 = x.addr(offsetOf(kHandler14));
    record.unknown20 = x.addr(offsetOf(kHandler20));
    x.ret(r2);
}
void handlerRecordRegions(SwapCtx &x, Regions &out) { out.push_back({x.arg(2), sizeof(HandlerRecord)}); }
SwapReg reg_InitHandlerRecord({"libduel_draw.InitHandlerRecord", MODULE, offsetOf(0x09A391A4), swap_InitHandlerRecord, false, handlerRecordRegions});

/* ---- A window block of the duel screen that is drawn centred on a point ---- */
constexpr uint32_t kCentredWindow = 0x09E6A70C;
struct WindowPlacement {        /* the fields of an engine window block (see libtitle's Window) that the centring uses */
    uint8_t unknown00[0x58];
    int16_t x;                  /* +0x58 left edge */
    int16_t y;                  /* +0x5A top edge */
    uint8_t unknown5C[0x10];
    int16_t width;              /* +0x6C */
};
static_assert(offsetof(WindowPlacement, width) == 0x6C, "WindowPlacement layout");

/* FUN_09a3cb50(): frees the window's items and closes it. */
void swap_ClearCentredWindow(SwapCtx &x) { x.ret(x.callNid(nid::ClearWindow, kCentredWindow)); }
SwapReg reg_ClearCentredWindow({"libduel_draw.ClearCentredWindow", MODULE, offsetOf(0x09A3CB50), swap_ClearCentredWindow});

/* FUN_09a3cb5c(): one frame of the window; its answer (-1 while open, else the chosen button). */
void swap_UpdateCentredWindow(SwapCtx &x) { x.ret(x.callNid(nid::UpdateWindow, kCentredWindow)); }
SwapReg reg_UpdateCentredWindow({"libduel_draw.UpdateCentredWindow", MODULE, offsetOf(0x09A3CB5C), swap_UpdateCentredWindow});

/* FUN_09a3cb68(cursor, centreX, top): places the window with its middle on centreX (half the width, rounded toward zero) and its top
 * at `top`, draws it on the list and returns the new cursor. */
void swap_DrawCentredWindow(SwapCtx &x) {
    const uint32_t cursor = x.arg(0);
    const int32_t centreX = (int32_t)x.arg(1);
    const uint32_t top = x.arg(2);
    WindowPlacement &window = x.at<WindowPlacement>(kCentredWindow);
    window.y = (int16_t)top;
    window.x = (int16_t)(centreX - window.width / 2);
    GuestStack frame(x, 32);
    const uint32_t cursorAddress = frame.addr() + 28;
    x.at<uint32_t>(cursorAddress) = cursor;
    x.c->r[4] = cursorAddress;
    x.c->r[5] = kCentredWindow;   /* r6 still holds `top`, as in the original */
    x.callNidKeepRegs(nid::DrawWindow);
    x.ret(x.at<uint32_t>(cursorAddress));
}
SwapReg reg_DrawCentredWindow({"libduel_draw.DrawCentredWindow", MODULE, offsetOf(0x09A3CB68), swap_DrawCentredWindow});

/* ---- Graphics list 7 ---- */
constexpr uint32_t kStencilList = 7;
constexpr uint32_t kKindKeepingStencil = 33;   /* (guess) the one kind that leaves list 7 as it is */

/* FUN_09a4c0b0(kind): unless kind is 33, records list 7 with one command: stencil test off. r2 is EndList's answer, or unchanged. */
void swap_ResetStencilList(SwapCtx &x) {
    const uint32_t kind = x.arg(0);
    if (kind == kKindKeepingStencil) return;
    uint32_t cur = ehsys::BeginList(x, kStencilList);
    cur = ehsys::DisableState(x, cur, ehsys::kStencilTest);
    x.ret(x.callNid(nid::EndList, cur));
}
SwapReg reg_ResetStencilList({"libduel_draw.ResetStencilList", MODULE, offsetOf(0x09A4C0B0), swap_ResetStencilList});

/* ---- Blocks cleared to zero (what they hold is not mapped yet) ---- */
constexpr uint32_t kBlock09E6AF6C = 0x09E6AF6C, kBlock09E6AF6CSize = 12;
constexpr uint32_t kLifePointBlock = 0x09E6AFC4, kLifePointBlockSize = 48;   /* holds kLifePointPerspective and the three LP textures */
/* A text overlay drawn next to the life points: shown flag, a word and the text (read by FUN_09a684d4). */
struct TextOverlay { uint32_t unknown00; uint32_t unknown04; uint32_t unknown08; };
static_assert(sizeof(TextOverlay) == 12, "TextOverlay size");
constexpr uint32_t kTextOverlay = 0x09E6AFF4;
constexpr uint32_t kCameraSlots = 0x09E6B030, kCameraSlotCount = 3;

/* FUN_09a5e124(): clears the 12-byte block at 0x09E6AF6C. */
void swap_ClearBlock09E6AF6C(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kBlock09E6AF6C, 0, kBlock09E6AF6CSize)); }
void block6F6CRegions(SwapCtx &, Regions &out) { out.push_back({kBlock09E6AF6C, kBlock09E6AF6CSize}); }
SwapReg reg_ClearBlock09E6AF6C({"libduel_draw.ClearBlock09E6AF6C", MODULE, offsetOf(0x09A5E124), swap_ClearBlock09E6AF6C, false, block6F6CRegions});

/* FUN_09a65aa8(): clears the life-point display block (projection and textures included). */
void swap_ClearLifePointBlock(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kLifePointBlock, 0, kLifePointBlockSize)); }
void lifePointBlockRegions(SwapCtx &, Regions &out) { out.push_back({kLifePointBlock, kLifePointBlockSize}); }
SwapReg reg_ClearLifePointBlock({"libduel_draw.ClearLifePointBlock", MODULE, offsetOf(0x09A65AA8), swap_ClearLifePointBlock, false, lifePointBlockRegions});

/* FUN_09a684ac() and FUN_09a684c0() (two identical copies): clear the text overlay. */
void swap_ClearTextOverlay(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kTextOverlay, 0, sizeof(TextOverlay))); }
void textOverlayRegions(SwapCtx &, Regions &out) { out.push_back({kTextOverlay, sizeof(TextOverlay)}); }
SwapReg reg_ClearTextOverlay({"libduel_draw.ClearTextOverlay", MODULE, offsetOf(0x09A684AC), swap_ClearTextOverlay, false, textOverlayRegions});
SwapReg reg_ClearTextOverlayCopy({"libduel_draw.ClearTextOverlayCopy", MODULE, offsetOf(0x09A684C0), swap_ClearTextOverlay, false, textOverlayRegions});

/* FUN_09a69b0c(): clears the three saved camera matrices. */
void swap_ClearCameraSlots(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kCameraSlots, 0, kCameraSlotCount * sizeof(Matrix4x4))); }
void cameraSlotRegions(SwapCtx &, Regions &out) { out.push_back({kCameraSlots, kCameraSlotCount * sizeof(Matrix4x4)}); }
SwapReg reg_ClearCameraSlots({"libduel_draw.ClearCameraSlots", MODULE, offsetOf(0x09A69B0C), swap_ClearCameraSlots, false, cameraSlotRegions});

/* ---- The card name banner ---- */
struct CardNameBanner {
    int32_t cardId;             /* +0x00 */
    uint32_t cardName;          /* +0x04 guest address of the card's name */
    uint8_t unknown08[0x1C];
    int32_t unknown24;          /* +0x24 reset to -1 */
};
static_assert(sizeof(CardNameBanner) == 40, "CardNameBanner size");
constexpr uint32_t kCardNameBanner = 0x09E6B000;
constexpr uint32_t kRequestedBannerCard = 0x09E6B02C;   /* the card id the banner is reset to (kept apart from the banner) */
constexpr int32_t kFirstCardId = 4007, kLastCardId = 6957;   /* (guess) the range of card ids the banner accepts */

/* FUN_09a686bc(): clears the banner, sets its +0x24 word to -1, takes the requested card id (clamped to 4007..6957) and its name. r2 is
 * the name's address. */
void swap_ResetCardNameBanner(SwapCtx &x) {
    x.callNid(nid::MemSet, kCardNameBanner, 0, sizeof(CardNameBanner));
    CardNameBanner &banner = x.at<CardNameBanner>(kCardNameBanner);
    banner.unknown24 = -1;
    int32_t card = (int32_t)x.at<uint32_t>(kRequestedBannerCard);
    if (card < kFirstCardId) card = kFirstCardId;
    if (card > kLastCardId) card = kLastCardId;
    banner.cardId = card;
    const uint32_t name = ehsys::CardName(x, (uint32_t)card);
    x.at<CardNameBanner>(kCardNameBanner).cardName = name;
    x.ret(name);
}
void cardNameBannerRegions(SwapCtx &, Regions &out) { out.push_back({kCardNameBanner, sizeof(CardNameBanner)}); }
SwapReg reg_ResetCardNameBanner({"libduel_draw.ResetCardNameBanner", MODULE, offsetOf(0x09A686BC), swap_ResetCardNameBanner, false, cardNameBannerRegions});

/* ---- A four-float tween ---- */
struct TweenClock { uint8_t unknown00[0x14]; float unknown14; };   /* +0x14 (guess) the time elapsed */
struct VectorTween {
    float current[4];           /* +0x00 */
    uint8_t unknown10[0x20];
    float from[4];              /* +0x30 */
    float to[4];                /* +0x40 */
    float duration;             /* +0x50 */
};
static_assert(offsetof(VectorTween, from) == 0x30 && offsetof(VectorTween, duration) == 0x50, "VectorTween layout");
constexpr uint32_t kTweenRequestFlag = 11;   /* (guess) the request flag raised while the tween moves */

/* FUN_09a5e7b8(clock, tween): while the elapsed time is below the duration (or either is not a number), current = from + (to - from) *
 * elapsed / duration and request flag 11 is raised; afterwards current = to. r2 is the flag call's answer, or unchanged. */
void swap_UpdateVectorTween(SwapCtx &x) {
    const uint32_t clockAddress = x.arg(0), tweenAddress = x.arg(1);
    const float elapsed = x.at<TweenClock>(clockAddress).unknown14;
    VectorTween &tween = x.at<VectorTween>(tweenAddress);
    const float duration = tween.duration;
    if (elapsed >= duration) {
        for (int i = 0; i < 4; i++) tween.current[i] = tween.to[i];
        return;
    }
    x.c->f[12].f = elapsed / duration;
    x.callNid(nid_more::LerpVector4, tweenAddress, tweenAddress + offsetof(VectorTween, from), tweenAddress + offsetof(VectorTween, to));
    x.ret(x.callNid(nid::SetRequestFlag, kTweenRequestFlag));
}
void vectorTweenRegions(SwapCtx &x, Regions &out) {
    out.push_back({x.arg(1), sizeof(float) * 4});
    out.push_back({kRequestFlags, 96});
}
SwapReg reg_UpdateVectorTween({"libduel_draw.UpdateVectorTween", MODULE, offsetOf(0x09A5E7B8), swap_UpdateVectorTween, false, vectorTweenRegions});

/* ---- Camera slots ---- */
constexpr uint32_t kViewMatrixMode = 1;   /* MatrixMode: 1 = view */

/* FUN_09a69b20(slot): copies the current view matrix into camera slot `slot` (64 bytes each), then selects the matrix stack that was
 * selected before. r2 is MatrixMode's answer. */
void swap_StoreViewMatrixInSlot(SwapCtx &x) {
    const uint32_t slot = x.arg(0);
    const uint32_t previousMode = x.callNid(nid_more::GetMatrixMode);
    x.callNid(nid::MatrixMode, kViewMatrixMode);
    x.callNid(nid::GetCurrentMatrix34, kCameraSlots + slot * sizeof(Matrix4x4));
    x.ret(x.callNid(nid::MatrixMode, previousMode));
}
SwapReg reg_StoreViewMatrixInSlot({"libduel_draw.StoreViewMatrixInSlot", MODULE, offsetOf(0x09A69B20), swap_StoreViewMatrixInSlot});

/* ---- UI flags ---- */
/* FUN_09a719a0(): sets the engine's UI flags for the duel: in UI mode 0, flag 1 and the wide line height; in any other mode, flag 8 and
 * the normal line height; then flags 4 and 2 in both. r2 is the last call's answer. */
void swap_ConfigureDuelUiFlags(SwapCtx &x) {
    if (x.callNid(nid::GetUiMode) == 0) {
        x.callNid(nid::SetUiFlag1, 1);
        x.callNid(nid::SetWideScreenFlag, 1);
    } else {
        x.callNid(nid::SetUiFlag8, 1);
        x.callNid(nid::SetWideScreenFlag, 0);
    }
    x.callNid(nid::SetUiFlag4, 1);
    x.ret(x.callNid(nid::SetUiFlag2, 1));
}
SwapReg reg_ConfigureDuelUiFlags({"libduel_draw.ConfigureDuelUiFlags", MODULE, offsetOf(0x09A719A0), swap_ConfigureDuelUiFlags});

/* ---- Help scene ---- */
constexpr uint32_t kHelpSceneStep = 0x09E6B69C;   /* (guess) step of the help scene: 0 opening, 1 running, 2 closing */
constexpr uint32_t kHelpSceneStepClosing = 2;
constexpr uint32_t kDrawFlagsHelpClose = 0x87;    /* (guess) drawing-option bits 0..2 and 7 */

/* FUN_09a74cc4(): closes the help scene: step 2, drawing options 0x87 on, a 16-frame fade to black. r2 is the fade call's answer. */
void swap_CloseHelpSceneWithFade(SwapCtx &x) {
    x.at<uint32_t>(kHelpSceneStep) = kHelpSceneStepClosing;
    x.callLocal(fn::SetDrawFlags, kDrawFlagsHelpClose, 1);
    x.ret(x.callNid(nid::StartFade, kFadeModeOut, kFadeColourBlack, kFadeFrames));
}
SwapReg reg_CloseHelpSceneWithFade({"libduel_draw.CloseHelpSceneWithFade", MODULE, offsetOf(0x09A74CC4), swap_CloseHelpSceneWithFade});

/* ---- Voice tables ---- */
struct SortedTable { uint32_t address, count, stride; };
constexpr SortedTable kVoiceTables[] = {
    {0x09A8937C, 312, 36},   /* the voice events (character_voice.cpp kVoiceEventTable) */
    {0x09A8BF5C, 29, 12},    /* (guess) a voice table of 12-byte records */
    {0x09A8C0B8, 29, 12},    /* (guess) a voice table of 12-byte records */
    {0x09A8C214, 41, 28},    /* the voice casts (character_voice.cpp kVoiceCastTable) */
};
constexpr uint32_t kCompareFirstWord = 0x09A2EE1C;   /* compare function: first word of a minus first word of b */

/* FUN_09a74d00(): sorts the four voice tables by their first word, so they can be searched. r2 is the last Sort's answer. */
void swap_SortVoiceTables(SwapCtx &x) {
    const uint32_t compare = x.addr(offsetOf(kCompareFirstWord));
    uint32_t r2 = x.c->r[2];
    for (const SortedTable &table : kVoiceTables) r2 = x.callNid(nid::Sort, x.addr(offsetOf(table.address)), table.count, table.stride, compare);
    x.ret(r2);
}
void voiceTableRegions(SwapCtx &x, Regions &out) {
    for (const SortedTable &table : kVoiceTables) out.push_back({x.addr(offsetOf(table.address)), table.count * table.stride});
}
SwapReg reg_SortVoiceTables({"libduel_draw.SortVoiceTables", MODULE, offsetOf(0x09A74D00), swap_SortVoiceTables, false, voiceTableRegions});

/* ---- A record with a 64-byte mark table ---- */
struct MarkRecord {
    uint8_t unknown00[0x60];
    uint8_t marks[64];          /* +0x60 set to 0xFF (none) */
    int32_t unknownA0;          /* reset to -1 */
    uint32_t unknownA4;         /* reset to 0 */
    uint32_t unknownA8;         /* reset to 0 */
};
static_assert(offsetof(MarkRecord, marks) == 0x60 && offsetof(MarkRecord, unknownA8) == 0xA8, "MarkRecord layout");
constexpr uint32_t kNoMark = 0xFF;

/* FUN_09a74f1c(record): resets the record's +0xA0 word to -1, +0xA4 and +0xA8 to 0 and fills its 64 marks with 0xFF. r2 is memset's. */
void swap_ResetMarkRecord(SwapCtx &x) {
    const uint32_t recordAddress = x.arg(0);
    MarkRecord &record = x.at<MarkRecord>(recordAddress);
    record.unknownA8 = 0;
    record.unknownA0 = -1;
    record.unknownA4 = 0;
    x.ret(x.callNid(nid::MemSet, recordAddress + offsetof(MarkRecord, marks), kNoMark, sizeof(record.marks)));
}
void markRecordRegions(SwapCtx &x, Regions &out) { out.push_back({x.arg(0) + offsetof(MarkRecord, marks), sizeof(MarkRecord) - offsetof(MarkRecord, marks)}); }
SwapReg reg_ResetMarkRecord({"libduel_draw.ResetMarkRecord", MODULE, offsetOf(0x09A74F1C), swap_ResetMarkRecord, false, markRecordRegions});

/* ---- Card lists ---- */
constexpr uint32_t kListedCardIds = 0x09E6B6A4;   /* guest address of an array of card ids (words) */

/* FUN_09a75e50(index): the name of the index-th card of the listed card ids. */
void swap_GetListedCardName(SwapCtx &x) {
    const uint32_t index = x.arg(0);
    const uint32_t ids = x.at<uint32_t>(kListedCardIds);
    x.ret(ehsys::CardName(x, x.at<uint32_t>(ids + index * 4)));
}
SwapReg reg_GetListedCardName({"libduel_draw.GetListedCardName", MODULE, offsetOf(0x09A75E50), swap_GetListedCardName, true});

/* FUN_09a760bc(a, b): Sort compare function for two card ids: sort key of *a minus sort key of *b. */
void swap_CompareCardsBySortKey(SwapCtx &x) {
    const uint32_t cardA = x.at<uint32_t>(x.arg(0)), cardB = x.at<uint32_t>(x.arg(1));
    const uint32_t keyA = x.callNid(nid_more::CardSortKey, cardA);
    const uint32_t keyB = x.callNid(nid_more::CardSortKey, cardB);
    x.ret(keyA - keyB);
}
SwapReg reg_CompareCardsBySortKey({"libduel_draw.CompareCardsBySortKey", MODULE, offsetOf(0x09A760BC), swap_CompareCardsBySortKey, true});

/* ---- Screen sides and players ---- */
constexpr uint32_t kSecondPlayer = 1;

/* FUN_09a76368(): maps the screen sides to the engine players: when player 1 is the one viewing, side 0 is player 1 and side 1 is player
 * 0, else the identity. Both directions of the map get the same values. r2 is IsViewPlayer's answer. */
void swap_MapScreenSidesToPlayers(SwapCtx &x) {
    const uint32_t viewIsSecond = x.callNid(eng_export::IsViewPlayer, kSecondPlayer);
    DuelSideMappings &map = x.at<DuelSideMappings>(kSideToDuelPlayer);
    map.viewSideByDuelPlayer[0] = viewIsSecond != 0 ? 1 : 0;
    map.viewSideByDuelPlayer[1] = viewIsSecond != 0 ? 0 : 1;
    map.duelPlayerByViewSide[0] = map.viewSideByDuelPlayer[0];
    map.duelPlayerByViewSide[1] = map.viewSideByDuelPlayer[1];
    x.ret(viewIsSecond);
}
void sideMapRegions(SwapCtx &, Regions &out) { out.push_back({kSideToDuelPlayer, 16}); }
SwapReg reg_MapScreenSidesToPlayers({"libduel_draw.MapScreenSidesToPlayers", MODULE, offsetOf(0x09A76368), swap_MapScreenSidesToPlayers, false, sideMapRegions});

uint32_t playerOfSide(SwapCtx &x, uint32_t side) { return x.at<DuelSideMappings>(kSideToDuelPlayer).duelPlayerByViewSide[side]; }

/* FUN_09a764cc(side): cards in the hand of the player behind a screen side. */
void swap_GetSideHandCount(SwapCtx &x) { x.ret(x.callNid(eng_more::GetHandCount, playerOfSide(x, x.arg(0)))); }
SwapReg reg_GetSideHandCount({"libduel_draw.GetSideHandCount", MODULE, offsetOf(0x09A764CC), swap_GetSideHandCount, true});

/* FUN_09a764e4(side): cards in the deck of the player behind a screen side. */
void swap_GetSideDeckCount(SwapCtx &x) { x.ret(x.callNid(eng_more::GetDeckCount, playerOfSide(x, x.arg(0)))); }
SwapReg reg_GetSideDeckCount({"libduel_draw.GetSideDeckCount", MODULE, offsetOf(0x09A764E4), swap_GetSideDeckCount, true});

}  // namespace
