/* libduel_draw: a group of small helpers of the duel screen: the module's start (sorting its lookup tables and registering its main loop),
 * block clears, the two draw heaps, scene-record list walks, a keyframed colour, the left card panel and texture set-up for a display
 * list. Names shared with other files are in draw_data.h; engine calls in ../common/ehsys.h; everything new is local to this file. */
#include "../common/swap.h"
#include "../common/ehsys.h"
#include "draw_data.h"

#include <math.h>

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;
namespace nid = ehsys::nid;

/* Engine functions without a name in ehsys.h yet (BOOT exports). */
namespace nid_more {
constexpr uint32_t EvaluateKeyframeCurve = 0x0D00F3B7;   /* (guess) (curve, time in f12) -> f0: a curve is {key count, keys}; keys are 16 bytes
                                                             starting {time (u32), value (float)}; 0.0 without keys (BOOT 0882E078) */
constexpr uint32_t SetGimTextureFrame = 0x1673F2B1;      /* (cursor, GIM picture, frame) binds one frame of a GIM picture as the texture
                                                             (BOOT 08834DF0; BOOT's GimSetTexture passes frame 0) */
constexpr uint32_t SetTextureEnvColour = 0xD5E5A748;     /* (cursor, rgb) graphics command 0xCA, the texture environment colour (BOOT 0883B1D8) */
constexpr uint32_t DrawCardList = 0x0441C9EF;            /* (guess) (cursor, a, b, list) draws one card list record (BOOT 08852678) */
constexpr uint32_t DrawCardListPair = 0xD62744B5;        /* (guess) (cursor, a, b, list, second list) draws two card list records (BOOT 088529B8) */
}

/* Exports of libduel_eng without a name in draw_data.h yet. */
namespace eng_more {
constexpr uint32_t GetActiveStepCode = 0xE32C01D3;   /* (guess) no arguments: 0 while an engine flag word is clear, else an engine step code
                                                        (libduel_eng 09E9C6A8); the panel flag below is on for codes 4..10 */
}

/* ---- module start ---- */

/* The four lookup tables of the module image that FindSortedTableIndex searches; sorted once at start by their first word. */
struct LookupTable { uint32_t address, count, recordBytes; };
constexpr LookupTable kLookupTables[] = {
    {0x09A82CE4, 38, 24},
    {0x09A83214, 4, 180},
    {0x09A83764, 35, 16},
    {0x09A83AC4, 13, 20},
};
constexpr uint32_t kCompareFirstWord = 0x09A16454;   /* the module's sort compare: the records' first words, unsigned */

/* FUN_09a15300(): sorts the module's four lookup tables. r2 is what the last sort left. */
void swap_SortLookupTables(SwapCtx &x) {
    uint32_t r2 = x.c->r[2];
    for (const LookupTable &t : kLookupTables)
        r2 = x.callNid(nid::Sort, x.addr(offsetOf(t.address)), t.count, t.recordBytes, x.addr(offsetOf(kCompareFirstWord)));
    x.ret(r2);
}
void lookupTableRegions(SwapCtx &x, Regions &out) {
    for (const LookupTable &t : kLookupTables) out.push_back({x.addr(offsetOf(t.address)), t.count * t.recordBytes});
}
SwapReg reg_SortLookupTables({"libduel_draw.SortLookupTables", MODULE, offsetOf(0x09A15300), swap_SortLookupTables, false, lookupTableRegions});

/* The main loop, exit function and data block the module registers with the engine at start. */
constexpr uint32_t kModuleMain = 0x09A177E4, kModuleExit = 0x09A179E0;
constexpr uint32_t kModuleScriptData = 0x09E4CAD0;

/* FUN_09a16f68(argumentBytes): the module's entry point. With no start arguments (0 or less) it registers the module's main and exit
 * functions with the engine; it returns 0 either way. */
void swap_DuelDrawModuleStart(SwapCtx &x) {
    const int32_t argumentBytes = (int32_t)x.arg(0);
    if (argumentBytes <= 0) x.callNid(nid::RegisterScript, x.addr(offsetOf(kModuleMain)), x.addr(offsetOf(kModuleExit)), kModuleScriptData);
    x.ret(0);
}
SwapReg reg_DuelDrawModuleStart({"libduel_draw.DuelDrawModuleStart", MODULE, offsetOf(0x09A16F68), swap_DuelDrawModuleStart});

/* ---- archives ---- */

/* A load request whose finished archive is registered with the engine. */
struct ArchiveLoad {
    uint8_t unknown00[0xAC];
    uint32_t archive;      /* +0xAC the loaded archive in memory */
    uint32_t unknownB0;    /* +0xB0 cleared once the archive is registered */
};
static_assert(sizeof(ArchiveLoad) == 0xB4, "ArchiveLoad layout");
constexpr uint32_t kArchiveSlotDuelDraw = 0;   /* (guess) the engine's archive slot the duel drawing uses */

/* FUN_09a167cc(load, result): the load callback of an archive. A negative result (failed) returns 0; otherwise the archive goes to slot 0
 * of the engine and 1 is returned. */
void swap_RegisterLoadedArchive(SwapCtx &x) {
    const uint32_t load = x.arg(0);
    const int32_t result = (int32_t)x.arg(1);
    if (result < 0) { x.ret(0); return; }
    const uint32_t archive = x.at<ArchiveLoad>(load).archive;
    x.callNid(nid::RegisterArchive, kArchiveSlotDuelDraw, archive);
    x.at<ArchiveLoad>(load).unknownB0 = 0;
    x.ret(1);
}
SwapReg reg_RegisterLoadedArchive({"libduel_draw.RegisterLoadedArchive", MODULE, offsetOf(0x09A167CC), swap_RegisterLoadedArchive});

/* ---- words and blocks the drawing code clears or sets ---- */

/* A word stored next to a 160-byte block at 0x09E67FD8 (both cleared together elsewhere); its meaning is not mapped yet. */
constexpr uint32_t kDrawWord09E67FD4 = 0x09E67FD4;

/* FUN_09a17644(value): stores the word (a jump into the tail of FUN_09a32110). r2 is left as it was. */
void swap_SetDrawWord09E67FD4(SwapCtx &x) { x.at<uint32_t>(kDrawWord09E67FD4) = x.arg(0); }
void drawWord09E67FD4Regions(SwapCtx &, Regions &out) { out.push_back({kDrawWord09E67FD4, 4}); }
SwapReg reg_SetDrawWord09E67FD4({"libduel_draw.SetDrawWord09E67FD4", MODULE, offsetOf(0x09A17644), swap_SetDrawWord09E67FD4, false, drawWord09E67FD4Regions});

/* All the per-player scene records (two players' 0xB00-byte blocks and the field part after them). */
constexpr uint32_t kSceneRecordsBytes = 0x16B20;

/* FUN_09a1b068(): clears every scene record. r2 is what the engine's memset returns. */
void swap_ClearSceneRecords(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kSceneRecords, 0, kSceneRecordsBytes)); }
void sceneRecordsRegions(SwapCtx &, Regions &out) { out.push_back({kSceneRecords, kSceneRecordsBytes}); }
SwapReg reg_ClearSceneRecords({"libduel_draw.ClearSceneRecords", MODULE, offsetOf(0x09A1B068), swap_ClearSceneRecords, false, sceneRecordsRegions});

/* Blocks of the drawing state that some helpers only clear; what they hold is not mapped yet. */
constexpr uint32_t kDrawBlock09E64180 = 0x09E64180, kDrawBlock09E64180Bytes = 60;
constexpr uint32_t kDrawBlock09E643F0 = 0x09E643F0, kDrawBlock09E643F0Bytes = 156;

/* FUN_09a22708(): clears the 60-byte block. r2 is the memset result. */
void swap_ClearDrawBlock09E64180(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kDrawBlock09E64180, 0, kDrawBlock09E64180Bytes)); }
void drawBlock09E64180Regions(SwapCtx &, Regions &out) { out.push_back({kDrawBlock09E64180, kDrawBlock09E64180Bytes}); }
SwapReg reg_ClearDrawBlock09E64180({"libduel_draw.ClearDrawBlock09E64180", MODULE, offsetOf(0x09A22708), swap_ClearDrawBlock09E64180, false, drawBlock09E64180Regions});

/* FUN_09a27f98() and FUN_09a27fac(): two identical functions that clear the 156-byte block. r2 is the memset result. */
void swap_ClearDrawBlock09E643F0(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kDrawBlock09E643F0, 0, kDrawBlock09E643F0Bytes)); }
void drawBlock09E643F0Regions(SwapCtx &, Regions &out) { out.push_back({kDrawBlock09E643F0, kDrawBlock09E643F0Bytes}); }
SwapReg reg_ClearDrawBlock09E643F0({"libduel_draw.ClearDrawBlock09E643F0", MODULE, offsetOf(0x09A27F98), swap_ClearDrawBlock09E643F0, false, drawBlock09E643F0Regions});
SwapReg reg_ClearDrawBlock09E643F0Copy({"libduel_draw.ClearDrawBlock09E643F0Copy", MODULE, offsetOf(0x09A27FAC), swap_ClearDrawBlock09E643F0, false, drawBlock09E643F0Regions});

/* A 44-byte block that remembers a screen side and the other side. */
struct SidePairState {
    uint8_t unknown00[0x18];
    uint32_t side;        /* +0x18 the side given (0 or 1) */
    uint32_t otherSide;   /* +0x1C 1 - side */
    uint8_t unknown20[0x0C];
};
static_assert(sizeof(SidePairState) == 44, "SidePairState layout");
constexpr uint32_t kSidePairState = 0x09E6448C;

/* FUN_09a2859c(side): clears the block and stores the side and the other side. r2 is the memset result. */
void swap_ResetSidePairState(SwapCtx &x) {
    const uint32_t side = x.arg(0);
    const uint32_t r2 = x.callNid(nid::MemSet, kSidePairState, 0, sizeof(SidePairState));
    SidePairState &state = x.at<SidePairState>(kSidePairState);
    state.side = side;
    state.otherSide = 1 - side;
    x.ret(r2);
}
void sidePairRegions(SwapCtx &, Regions &out) { out.push_back({kSidePairState, sizeof(SidePairState)}); }
SwapReg reg_ResetSidePairState({"libduel_draw.ResetSidePairState", MODULE, offsetOf(0x09A2859C), swap_ResetSidePairState, false, sidePairRegions});

/* A word set just before drawing-option bit 0x10 and request flag 12 are raised; its meaning is not mapped yet. */
constexpr uint32_t kRequest12Value = 0x09E644B4;
constexpr uint32_t kDrawFlagRequest12 = 0x10;   /* (guess) the drawing option that goes with request 12 */
constexpr uint32_t kRequestFlag12 = 12;

/* FUN_09a28628(value): stores the value, sets drawing option 0x10 and raises the engine's request flag 12. r2 is what the request call
 * leaves. */
void swap_StoreValueAndRaiseRequest12(SwapCtx &x) {
    x.at<uint32_t>(kRequest12Value) = x.arg(0);
    x.callLocal(fn::SetDrawFlags, kDrawFlagRequest12, 1);
    x.ret(x.callNid(nid::SetRequestFlag, kRequestFlag12));
}
void request12Regions(SwapCtx &, Regions &out) {
    out.push_back({kRequest12Value, 4});
    out.push_back({kDrawFlagsWord, 4});
    out.push_back({kRequestFlags, 96});
}
SwapReg reg_StoreValueAndRaiseRequest12({"libduel_draw.StoreValueAndRaiseRequest12", MODULE, offsetOf(0x09A28628), swap_StoreValueAndRaiseRequest12, false, request12Regions});

/* Two window blocks of the duel screen (0x120 bytes apart); which windows they are is not mapped yet. */
constexpr uint32_t kDuelWindowA = 0x09E644D4, kDuelWindowB = 0x09E645F4;

/* FUN_09a2abb8(): clears both windows (frees their items). r2 is what the second clear leaves. Frees memory, so not verifiable. */
void swap_ClearWindowPair(SwapCtx &x) {
    x.callNid(nid::ClearWindow, kDuelWindowA);
    x.ret(x.callNid(nid::ClearWindow, kDuelWindowB));
}
SwapReg reg_ClearWindowPair({"libduel_draw.ClearWindowPair", MODULE, offsetOf(0x09A2ABB8), swap_ClearWindowPair});

/* ---- the two draw heaps ---- */

/* A second heap handle stored just before kDuelDrawHeapHandle; what it is used for is not mapped yet. */
constexpr uint32_t kSecondDrawHeapHandle = 0x09E6717C;

/* FUN_09a2d8bc(size): a block from the duel draw heap (0 on failure). */
void swap_AllocDuelDrawBlock(SwapCtx &x) {
    const uint32_t size = x.arg(0);
    x.ret(x.callNid(nid::Alloc, x.at<uint32_t>(kDuelDrawHeapHandle), size));
}
SwapReg reg_AllocDuelDrawBlock({"libduel_draw.AllocDuelDrawBlock", MODULE, offsetOf(0x09A2D8BC), swap_AllocDuelDrawBlock});

/* FUN_09a2d8cc(block): gives a block back to the duel draw heap. r2 is what the engine's Free leaves. */
void swap_FreeDuelDrawBlock(SwapCtx &x) {
    const uint32_t block = x.arg(0);
    x.ret(x.callNid(nid::Free, x.at<uint32_t>(kDuelDrawHeapHandle), block));
}
SwapReg reg_FreeDuelDrawBlock({"libduel_draw.FreeDuelDrawBlock", MODULE, offsetOf(0x09A2D8CC), swap_FreeDuelDrawBlock});

/* FUN_09a2d8e8(size): a block from the second draw heap (0 on failure). */
void swap_AllocSecondDrawBlock(SwapCtx &x) {
    const uint32_t size = x.arg(0);
    x.ret(x.callNid(nid::Alloc, x.at<uint32_t>(kSecondDrawHeapHandle), size));
}
SwapReg reg_AllocSecondDrawBlock({"libduel_draw.AllocSecondDrawBlock", MODULE, offsetOf(0x09A2D8E8), swap_AllocSecondDrawBlock});

/* FUN_09a2d8f8(block): gives a block back to the second draw heap. r2 is what the engine's Free leaves. */
void swap_FreeSecondDrawBlock(SwapCtx &x) {
    const uint32_t block = x.arg(0);
    x.ret(x.callNid(nid::Free, x.at<uint32_t>(kSecondDrawHeapHandle), block));
}
SwapReg reg_FreeSecondDrawBlock({"libduel_draw.FreeSecondDrawBlock", MODULE, offsetOf(0x09A2D8F8), swap_FreeSecondDrawBlock});

/* ---- queries ---- */

/* A scene record starts with list links: the next entry at +4. The record itself is the list's head, so an empty list points back at it. */
struct SceneListLinks { uint32_t unknown00; uint32_t next; };
constexpr int32_t kSceneListFirstA = 255, kSceneListFirstB = 0xFFFF;   /* (guess) two "no index" values that mean the first entry */

/* FUN_09a1cb04(player, slot, index): the index-th entry (from 0) of the list in one slot's scene record, or 0 when the list is shorter or
 * empty. The index values 255 and 0xFFFF give the first entry. */
void swap_GetSceneListEntry(SwapCtx &x) {
    const uint32_t player = x.arg(0), slot = x.arg(1);
    const int32_t index = (int32_t)x.arg(2);
    const uint32_t head = x.callLocal(fn::GetSceneRecord, player, slot);
    uint32_t entry = x.at<SceneListLinks>(head).next;
    if (entry == head) { x.ret(0); return; }
    if (index == kSceneListFirstA || index == kSceneListFirstB) { x.ret(entry); return; }
    for (int32_t i = 0; i < index && entry != head; ++i) entry = x.at<SceneListLinks>(entry).next;
    x.ret(entry != head ? entry : 0);
}
SwapReg reg_GetSceneListEntry({"libduel_draw.GetSceneListEntry", MODULE, offsetOf(0x09A1CB04), swap_GetSceneListEntry, true});

/* PSP float to int conversion that truncates (trunc.w.s): NaN gives the largest int, values out of range saturate. */
int32_t truncateToInt(float value) {
    if (value != value) return 0x7FFFFFFF;
    const double d = trunc((double)value);
    if (d >= 2147483648.0) return 0x7FFFFFFF;
    if (d <= -2147483648.0) return (int32_t)0x80000000;
    return (int32_t)d;
}

/* A keyframe curve: how many keys and where they are. */
struct KeyframeCurve { uint32_t keyCount, keys; };
static_assert(sizeof(KeyframeCurve) == 8, "KeyframeCurve layout");
constexpr float kColourScale = 255.0f;

/* FUN_09a18fa0(curves, first, time in f12): evaluates curves first, first+1 and first+2 at the time (red, green and blue from 0.0 to 1.0)
 * and returns them as a 0x00BBGGRR colour (each channel truncated, not clamped, as the game does). */
void swap_EvaluateCurveColour(SwapCtx &x) {
    const uint32_t curves = x.arg(0);
    const uint32_t first = x.arg(1);
    const float time = x.c->f[12].f;
    float channel[3];
    for (uint32_t i = 0; i < 3; ++i) {
        x.c->f[12].f = time;
        x.callNid(nid_more::EvaluateKeyframeCurve, curves + (first + i) * sizeof(KeyframeCurve));
        channel[i] = x.c->f[0].f;
    }
    const uint32_t red = (uint32_t)truncateToInt(kColourScale * channel[0]);
    const uint32_t green = (uint32_t)truncateToInt(kColourScale * channel[1]);
    const uint32_t blue = (uint32_t)truncateToInt(kColourScale * channel[2]);
    x.c->r[3] = red | (green << 8);
    x.ret(red | (green << 8) | (blue << 16));
}
SwapReg reg_EvaluateCurveColour({"libduel_draw.EvaluateCurveColour", MODULE, offsetOf(0x09A18FA0), swap_EvaluateCurveColour, true});

/* Two tables of the module image indexed by the duel speed option (0..3); what the values mean is not mapped yet. */
constexpr uint32_t kSpeedOptionFloats = 0x09A84C90;
constexpr uint32_t kSpeedOptionWords = 0x09A857E4;

/* FUN_09a216fc(): the float of kSpeedOptionFloats for the current speed option, in f0. r2 is the entry's address. */
void swap_GetSpeedTableFloat(SwapCtx &x) {
    const uint32_t option = x.callNidKeepRegs(nid::GetDuelSpeedOptionIndex);
    const uint32_t entry = kSpeedOptionFloats + option * sizeof(uint32_t);
    x.c->f[0].u = x.at<uint32_t>(entry);
    x.ret(entry);
}
SwapReg reg_GetSpeedTableFloat({"libduel_draw.GetSpeedTableFloat", MODULE, offsetOf(0x09A216FC), swap_GetSpeedTableFloat, true, nullptr, Swap::InF0});

/* FUN_09a2856c(): the word of kSpeedOptionWords for the current speed option. */
void swap_GetSpeedTableWord(SwapCtx &x) {
    const uint32_t option = x.callNidKeepRegs(nid::GetDuelSpeedOptionIndex);
    x.ret(x.at<uint32_t>(kSpeedOptionWords + option * sizeof(uint32_t)));
}
SwapReg reg_GetSpeedTableWord({"libduel_draw.GetSpeedTableWord", MODULE, offsetOf(0x09A2856C), swap_GetSpeedTableWord, true});

/* The packed cursor halfword uses the field cursor's zone bits (1..5); bit 14 is a mark whose meaning is not mapped yet. */
constexpr uint32_t kCursorMarkBit = 1u << 14;
constexpr uint32_t kMonsterZoneCount = 5;   /* (guess) zones 0..4 are the monster zones */
constexpr uint32_t kBattlePhase = 3;        /* (guess) the duel phase the engine reports during the battle phase */

/* FUN_09a2172c(_, cursor): 1 when the cursor (low halfword of the second argument) is in zone 0..4, carries the mark bit and the duel is in
 * phase 3; else 0. */
void swap_IsMarkedMonsterZoneInBattle(SwapCtx &x) {
    const uint32_t cursor = x.arg(1) & 0xFFFF;
    const uint32_t zone = (cursor >> kCursorZoneShift) & kCursorZoneMask;
    if (zone >= kMonsterZoneCount || (cursor & kCursorMarkBit) == 0) { x.ret(0); return; }
    /* FUN_09a7643c (GetDuelPhaseForView) is a jump to the engine with the caller's registers; pass them on the same way. */
    x.ret(x.callNidKeepRegs(eng_export::GetDuelPhaseForView) == kBattlePhase ? 1u : 0u);
}
SwapReg reg_IsMarkedMonsterZoneInBattle({"libduel_draw.IsMarkedMonsterZoneInBattle", MODULE, offsetOf(0x09A2172C), swap_IsMarkedMonsterZoneInBattle, true});

/* ---- drawing ---- */

/* Drawing option bit that FUN_09a1f4b0 keeps in step with the engine. */
constexpr uint32_t kDrawFlagActiveStep = 0x40;   /* (guess) on while side 0 can act and the engine's step code is 4..10 */
constexpr uint32_t kActiveStepFirst = 4, kActiveStepLast = 10;
constexpr int32_t kScreenSide0 = 0;

/* FUN_09a1f4b0(): sets drawing option 0x40 when side 0 can act and the engine's step code is 4..10 (a jump table whose seven entries all
 * lead to the same arm), clears it otherwise. r2 is what SetDrawFlags returns (whether the bit was set before). */
void swap_UpdateActiveStepDrawFlag(SwapCtx &x) {
    bool on = false;
    if (x.callLocal(fn::IsSideActing, (uint32_t)kScreenSide0) != 0) {
        const uint32_t step = x.callNid(eng_more::GetActiveStepCode);
        on = step - kActiveStepFirst <= kActiveStepLast - kActiveStepFirst;
    }
    x.ret(x.callLocal(fn::SetDrawFlags, kDrawFlagActiveStep, on ? 1u : 0u));
}
void activeStepRegions(SwapCtx &, Regions &out) { out.push_back({kDrawFlagsWord, 4}); }
SwapReg reg_UpdateActiveStepDrawFlag({"libduel_draw.UpdateActiveStepDrawFlag", MODULE, offsetOf(0x09A1F4B0), swap_UpdateActiveStepDrawFlag, false, activeStepRegions});

/* The left card panel: one or two card list records and a value passed with them. */
struct LeftCardPanel {
    uint8_t firstList[0x124];                     /* +0x000 the card list drawn alone, or the first of the pair */
    uint8_t secondList[0x4AC - 0x124];            /* +0x124 the second card list of the pair */
    uint32_t unknown4AC;                          /* +0x4AC passed as the second argument of the card list draws */
};
static_assert(offsetof(LeftCardPanel, secondList) == 0x124, "LeftCardPanel second list offset");
static_assert(offsetof(LeftCardPanel, unknown4AC) == 0x4AC, "LeftCardPanel word offset");
constexpr uint32_t kLeftCardPanel = 0x09E4D1A0;
constexpr uint32_t kLeftCardPanelLayout = 0x09E4D640;   /* 0..2: one list, 3..5: two lists, other values: nothing drawn */
constexpr uint32_t kLayoutFirstPair = 3, kLayoutCount = 6;

/* FUN_09a1a1ac(): records the board list with the left card panel, without depth test: one card list or a pair depending on the layout
 * word (a jump table: entries 0..2 one list, 3..5 two). Returns what EndList leaves. Changes the graphics lists, so not verifiable. */
void swap_DrawLeftCardPanel(SwapCtx &x) {
    uint32_t cur = ehsys::BeginList(x, kBoardList, 0);
    cur = ehsys::DisableState(x, cur, ehsys::kDepthTest);
    const uint32_t layout = x.at<uint32_t>(kLeftCardPanelLayout);
    if (layout < kLayoutCount) {
        const uint32_t value = x.at<LeftCardPanel>(kLeftCardPanel).unknown4AC;
        const uint32_t firstList = kLeftCardPanel + offsetof(LeftCardPanel, firstList);
        if (layout < kLayoutFirstPair) {
            cur = x.callNid(nid_more::DrawCardList, cur, value, 0, firstList);
        } else {
            const uint32_t secondList = kLeftCardPanel + offsetof(LeftCardPanel, secondList);
            cur = x.callNid(nid_more::DrawCardListPair, cur, value, 0, firstList, secondList);
        }
    }
    cur = ehsys::EnableState(x, cur, ehsys::kDepthTest);
    x.ret(x.callNid(nid::EndList, cur));
}
SwapReg reg_DrawLeftCardPanel({"libduel_draw.DrawLeftCardPanel", MODULE, offsetOf(0x09A1A1AC), swap_DrawLeftCardPanel});

/* How a texture is applied: texture function, environment colour, wrap and the UV offset and scale. */
struct TextureSetup {
    uint8_t unknown00[10];
    int8_t function;        /* +0x0A texture function */
    int8_t useAlpha;        /* +0x0B whether the texture's alpha is used */
    uint32_t envColour;     /* +0x0C texture environment colour */
    int8_t wrapU, wrapV;    /* +0x10 wrap modes */
    uint8_t unknown12[2];
    float offsetU, offsetV; /* +0x14 UV offset (v is flipped: 1 - offsetV is used) */
    float scaleU, scaleV;   /* +0x1C UV scale (v is used negated) */
};
static_assert(offsetof(TextureSetup, envColour) == 0x0C, "TextureSetup colour offset");
static_assert(offsetof(TextureSetup, offsetU) == 0x14, "TextureSetup offset offset");
static_assert(offsetof(TextureSetup, scaleV) == 0x20, "TextureSetup scale offset");

/* FUN_09a257bc(cursor, setup, picture): with both a set-up and a GIM picture, turns texturing on, binds frame 0 of the picture and applies
 * the set-up (function, environment colour, wrap, UV offset with v flipped, UV scale with v negated); without either one, turns texturing
 * off. Returns the new cursor. */
void swap_ApplyTextureSetup(SwapCtx &x) {
    uint32_t cur = x.arg(0);
    const uint32_t setupAddress = x.arg(1), picture = x.arg(2);
    if (setupAddress == 0 || picture == 0) {
        x.ret(ehsys::DisableState(x, cur, ehsys::kTexture2D));
        return;
    }
    const TextureSetup setup = x.at<TextureSetup>(setupAddress);
    cur = ehsys::EnableState(x, cur, ehsys::kTexture2D);
    cur = x.callNid(nid_more::SetGimTextureFrame, cur, picture, 0);
    cur = ehsys::SetTextureFunction(x, cur, (uint32_t)(int32_t)setup.function, (uint32_t)(int32_t)setup.useAlpha);
    cur = x.callNid(nid_more::SetTextureEnvColour, cur, setup.envColour);
    cur = ehsys::SetTextureWrap(x, cur, (uint32_t)(int32_t)setup.wrapU, (uint32_t)(int32_t)setup.wrapV);
    x.c->f[12].f = setup.offsetU;
    x.c->f[13].f = 1.0f - setup.offsetV;
    cur = x.callNid(nid::SetUvOffset, cur);
    x.c->f[12].f = setup.scaleU;
    x.c->f[13].f = setup.scaleV;
    x.c->f[13].u ^= 0x80000000u;   /* the sign flipped, as the game does it (also for NaN) */
    x.ret(x.callNid(nid::SetUvScale, cur));
}
SwapReg reg_ApplyTextureSetup({"libduel_draw.ApplyTextureSetup", MODULE, offsetOf(0x09A257BC), swap_ApplyTextureSetup});

}  // namespace
