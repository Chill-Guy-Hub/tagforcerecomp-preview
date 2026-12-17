/* libduel_draw: small scene, board, cursor and model helpers of the duel screen. Each one sets a scene word, asks the engine for something
 * or appends a few graphics commands to a display list. Names in draw_data.h; engine calls in ../common/ehsys.h. */
#include "../common/swap.h"
#include "../common/ehsys.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;
namespace nid = ehsys::nid;

/* FUN_09a2deac(mode): remembers the scene mode; a mode of 0 or more also raises the request flag with the same number. r2 is left as it
 * was (the engine call does not touch it). */
void swap_SetSceneMode(SwapCtx &x) {
    const uint32_t keepR2 = x.c->r[2];
    const int32_t mode = (int32_t)x.arg(0);
    x.at<uint32_t>(kSceneModeIndex) = (uint32_t)mode;
    if (mode >= 0) x.callNid(nid::SetRequestFlag, (uint32_t)mode);
    x.ret(keepR2);
}
void sceneModeRegions(SwapCtx &, Regions &out) {
    out.push_back({kSceneModeIndex, 4});
    out.push_back({kRequestFlags, 96});
}
SwapReg reg_SetSceneMode({"libduel_draw.SetSceneMode", MODULE, fn::SetSceneMode, swap_SetSceneMode, false, sceneModeRegions});

/* FUN_09a2ff1c(): raises two of the engine's request flags (42 and 45). */
void swap_MarkEffectRequests(SwapCtx &x) {
    const uint32_t keepR2 = x.c->r[2];
    x.callNid(nid::SetRequestFlag, kEffectRequestFlagA);
    x.callNid(nid::SetRequestFlag, kEffectRequestFlagB);
    x.ret(keepR2);
}
void requestFlagRegions(SwapCtx &, Regions &out) { out.push_back({kRequestFlags, 96}); }
SwapReg reg_MarkEffectRequests({"libduel_draw.MarkEffectRequests", MODULE, fn::MarkEffectRequests, swap_MarkEffectRequests, false, requestFlagRegions});

/* FUN_09a1f668(): records the board list with a single command, a full-screen viewport. Changes the graphics lists, so not verifiable. */
void swap_ResetBoardViewport(SwapCtx &x) {
    uint32_t cur = ehsys::BeginList(x, kBoardList);
    cur = x.callNid(nid::SetViewport, cur, kViewportCentre, kViewportCentre, kScreenWidth, kScreenHeight);
    x.ret(x.callNid(nid::EndList, cur));
}
SwapReg reg_ResetBoardViewport({"libduel_draw.ResetBoardViewport", MODULE, fn::ResetBoardViewport, swap_ResetBoardViewport});

/* FUN_09a20b94(cursor *): sets how the card piles are tinted. When kBoardWord09E4D650 is set and the graphics state asks for it, the piles
 * are drawn dark grey (texture function 4, no alpha, state 10 off); otherwise plain (texture function 1, white). Returns 0. */
void swap_SetPileColour(SwapCtx &x) {
    const uint32_t cursorPtr = x.arg(0);
    uint32_t cur = x.at<uint32_t>(cursorPtr);
    bool dimmed = false;
    if (x.at<uint32_t>(kBoardWord09E4D650) != 0) {
        const uint32_t graphicsState = x.callNidKeepRegs(nid::GetGraphicsState);   /* the original still has the pointer in r4 */
        dimmed = (x.at<uint32_t>(graphicsState) & kGraphicsStatePileDimBit) != 0;
    }
    if (dimmed) {
        cur = ehsys::SetTextureFunction(x, cur, 4, 0);
        cur = ehsys::DisableState(x, cur, 10);
        cur = ehsys::SetColor(x, cur, kPileColourDimmed);
    } else {
        cur = ehsys::SetTextureFunction(x, cur, 1, 0);
        cur = ehsys::SetColor(x, cur, kPileColourNormal);
    }
    x.at<uint32_t>(cursorPtr) = cur;
    x.ret(0);
}
SwapReg reg_SetPileColour({"libduel_draw.SetPileColour", MODULE, fn::SetPileColour, swap_SetPileColour});

/* FUN_09a22698(cursor, x, y, rect): draws one sprite-sheet rectangle unscaled at (x, y); returns the new cursor. */
void swap_DrawSpriteAt(SwapCtx &x) {
    uint32_t cur = x.arg(0);
    const int32_t screenX = (int32_t)x.arg(1), screenY = (int32_t)x.arg(2);
    const SpriteRect rect = x.at<SpriteRect>(x.arg(3));
    cur = ehsys::SetSpriteSize(x, cur, rect.width, rect.height, rect.width, rect.height);
    x.ret(ehsys::DrawSprite(x, cur, screenX, screenY, 0, rect.u, rect.v, 0, 0));
}
SwapReg reg_DrawSpriteAt({"libduel_draw.DrawSpriteAt", MODULE, fn::DrawSpriteAt, swap_DrawSpriteAt});

/* FUN_09a2652c(out): writes the field cursor to *out with its index made valid for the zone: zones 12 and 13 hold one card (index 0); in
 * zones 14 and 15 the cursor sits on the last card (count - 1, the counts from GetSideWord14 / GetSideWord1C); any other zone is copied
 * as it is. r2 is what the count call returned in zones 14 and 15, else unchanged. */
void swap_GetFieldCursor(SwapCtx &x) {
    const uint32_t out = x.arg(0);
    uint32_t r2 = x.c->r[2];
    const uint16_t cursor = x.at<uint16_t>(kFieldCursor);
    const uint32_t side = cursor & kCursorSideMask;
    const uint32_t zone = (cursor >> kCursorZoneShift) & kCursorZoneMask;
    uint32_t index;
    switch (zone) {
    case kCursorZone12:
    case kCursorZone13: index = 0; break;
    case kCursorZoneWord14: r2 = x.callLocal(fn::GetSideWord14, side); index = r2 - 1; break;
    case kCursorZoneWord1C: r2 = x.callLocal(fn::GetSideWord1C, side); index = r2 - 1; break;
    default:
        x.at<uint16_t>(out) = cursor;
        x.ret(r2);
        return;
    }
    const uint32_t keep = cursor & ~(kCursorIndexMask << kCursorIndexShift);
    x.at<uint16_t>(out) = (uint16_t)(keep | ((index & kCursorIndexMask) << kCursorIndexShift));
    x.ret(r2);
}
void fieldCursorRegions(SwapCtx &x, Regions &out) { out.push_back({x.arg(0), 2}); }
SwapReg reg_GetFieldCursor({"libduel_draw.GetFieldCursor", MODULE, fn::GetFieldCursor, swap_GetFieldCursor, false, fieldCursorRegions});

/* FUN_09a27214(cursor *, _, _, _, disable): a draw hook of the cursor model. Unless `disable` (the fifth argument) is set, turns the alpha
 * test on so fully transparent texels are skipped; otherwise turns it off. Returns 0. */
void swap_CursorAlphaTestHook(SwapCtx &x) {
    const uint32_t cursorPtr = x.arg(0);
    const bool disable = x.arg(4) != 0;
    uint32_t cur = x.at<uint32_t>(cursorPtr);
    if (!disable) {
        cur = ehsys::EnableState(x, cur, ehsys::kAlphaTest);
        cur = ehsys::AlphaFunc(x, cur, kAlphaGreater, kAlphaReference, kAlphaMask);
    } else {
        cur = ehsys::DisableState(x, cur, ehsys::kAlphaTest);
    }
    x.at<uint32_t>(cursorPtr) = cur;
    x.ret(0);
}
SwapReg reg_CursorAlphaTestHook({"libduel_draw.CursorAlphaTestHook", MODULE, fn::CursorAlphaTestHook, swap_CursorAlphaTestHook});

/* FUN_09a38d30(model): 1 once the model's animation has reached its last frame, else 0 (also 0 when the frame is not a number). */
void swap_IsModelAnimationDone(SwapCtx &x) {
    const uint32_t model = x.arg(0);
    const float lastFrame = (float)(int32_t)x.callNid(nid::GetModelProperty, model);
    x.callNid(nid::GetModelFrame, model);
    const float frame = x.c->f[0].f;
    x.ret(frame >= lastFrame ? 1u : 0u);
}
SwapReg reg_IsModelAnimationDone({"libduel_draw.IsModelAnimationDone", MODULE, fn::IsModelAnimationDone, swap_IsModelAnimationDone, true});

/* FUN_09a38d80(model): back to the model's first animation, then one update by zero frames so it shows the first frame. */
void swap_RewindModel(SwapCtx &x) {
    const uint32_t model = x.arg(0);
    x.callNid(nid::SelectModelAnimation, model, 0, 0);
    GuestStack update(x, 16);   /* the update parameters: all zero, so the step (first float) is 0 */
    for (uint32_t i = 0; i < 16; i += 4) x.at<uint32_t>(update.addr() + i) = 0;
    x.ret(x.callNid(nid::UpdateModel, model, update.addr()));
}
SwapReg reg_RewindModel({"libduel_draw.RewindModel", MODULE, fn::RewindModel, swap_RewindModel});

/* FUN_09a2e9f8(): leaves scene mode 5: sets drawing options 0..2, moves the scene step on and starts a 16-frame fade to black. */
void swap_CloseSceneMode5(SwapCtx &x) {
    x.callLocal(fn::SetDrawFlags, kDrawFlagsSceneMode5, 1);
    x.at<uint32_t>(kSceneModeStep) = kSceneModeStepClosing;
    x.ret(x.callNid(nid::StartFade, kFadeModeOut, kFadeColourBlack, kFadeFrames));
}
SwapReg reg_CloseSceneMode5({"libduel_draw.CloseSceneMode5", MODULE, fn::CloseSceneMode5, swap_CloseSceneMode5});

}  // namespace
