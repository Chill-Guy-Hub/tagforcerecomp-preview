/* libduel_draw: small helpers, batch B. The duel scene's state block (reset, its per-mode handler, its drawing bits, its window and its
 * input), a card picture panel, the framebuffer used as a texture, a few GE matrix helpers, sounds started or stopped once an animation
 * reaches a frame, and two values picked by the duel speed option. Engine calls in ../common/ehsys.h; new names are kept in this file. */
#include "../common/swap.h"
#include "../common/ehsys.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;
namespace nid = ehsys::nid;

/* Engine functions not named in ehsys.h yet (read from their BOOT code). */
namespace nid_more {
constexpr uint32_t TransposeMatrix4x4 = 0x3325AA47;   /* (out, in) out = the transpose of the 4x4 float matrix in; returns out */
constexpr uint32_t ScaleCurrentMatrix = 0x42C464D5;   /* (guess) (vector of 3 floats) scales the selected GE matrix's three axes by the vector (libfield names it TranslateB) */
}

/* Functions of this module that other files swap. */
namespace local_fn {
constexpr uint32_t GetFramebufferAddress = offsetOf(0x09A38024);        /* render_state.cpp */
constexpr uint32_t StripMatrixTranslation = offsetOf(0x09A3849C);       /* camera_matrix.cpp / matrix_stack.cpp */
constexpr uint32_t MultiplyModelViewProjection = offsetOf(0x09A38248);  /* render_state.cpp */
}

/* The duel scene's state block (68 bytes). draw_data.h already names two of its words: kSceneModeIndex (+4) and kSceneModeStep (+0x40). */
constexpr uint32_t kSceneState = 0x09E67188;
struct SceneState {
    uint32_t handlerIndex;     /* +0x00 the record of kSceneModeHandlers whose handler RunSceneModeHandler calls */
    int32_t mode;              /* +0x04 the scene mode (kSceneModeIndex); 0 or more also raises the request flag of the same number */
    uint8_t unknown08[0x24];
    uint32_t unknown2C;        /* +0x2C while not zero, RunSceneModeHandler does not call the handler */
    uint32_t unknown30;        /* +0x30 cleared by SetSceneDrawBitsClear30 */
    uint8_t unknown34[0x0C];
    uint32_t step;             /* +0x40 the scene step (kSceneModeStep) */
};
static_assert(sizeof(SceneState) == 68, "SceneState size");
static_assert(kSceneState + offsetof(SceneState, mode) == kSceneModeIndex, "SceneState mode is kSceneModeIndex");
static_assert(kSceneState + offsetof(SceneState, step) == kSceneModeStep, "SceneState step is kSceneModeStep");
constexpr uint32_t kSceneStepFirst = 0;   /* (guess) the step ResetSceneStepFadeOut goes back to */

/* Records of 20 bytes in the module's data; the word at +8 is a handler function (0 = none). */
constexpr uint32_t kSceneModeHandlers = 0x09A85CA4;
struct SceneModeHandler {
    uint8_t unknown00[8];
    uint32_t handler;
    uint8_t unknown0C[8];
};
static_assert(sizeof(SceneModeHandler) == 20, "SceneModeHandler stride");

/* The three drawing-option bits (0..2) these helpers switch together (what each one does is not mapped yet). */
constexpr uint32_t kSceneDrawBits = 0x7;
constexpr int32_t kDrawFlagsClear = 0, kDrawFlagsSet = 1;

/* The scene's input: while kSceneInputBlocked is not zero the scene reads an all-zero pad state (kBlankPadState, 40 bytes) instead of the
 * engine's. */
constexpr uint32_t kBlankPadState = 0x09E671D0, kBlankPadStateBytes = 40;
constexpr uint32_t kSceneInputBlocked = 0x09E671FC;

/* A window block of the scene (which window it is is not mapped yet). */
constexpr uint32_t kSceneWindow = 0x09E67204;

/* The card picture panel: drawn at (260, 45) on the board list. */
struct CardPictureRequest {
    uint32_t unknown00;
    uint32_t cardId;   /* +4 */
};
constexpr int32_t kCardPictureX = 260, kCardPictureY = 45;
constexpr uint32_t kTextureModulate = 0, kTextureUseAlpha = 1;
constexpr uint32_t kTextureFilterNearest = 0;
constexpr uint32_t kBlendAdd = 0, kBlendSourceAlpha = 2, kBlendOneMinusSourceAlpha = 3;
constexpr uint32_t kOpaqueWhite = 0xFFFFFFFF;

/* The framebuffer as a texture: 32-bit pixels (format 3), 512 pixels per line. */
constexpr uint32_t kPixelFormat8888 = 3, kFramebufferLinePixels = 512, kFramebufferPixelBytes = 4;
constexpr uint32_t kFrontFramebuffer = 0;   /* GetFramebufferAddress's argument: not 1 */

/* MatrixMode's matrices. */
constexpr uint32_t kMatrixProjection = 0, kMatrixView = 1;

/* Values picked by the duel speed option (GetDuelSpeedOptionIndex, 0..3); what they scale is not mapped yet. */
constexpr uint32_t kSpeedFloats = 0x09A8623C;   /* 4 floats */
constexpr uint32_t kSpeedWords = 0x09A8624C;    /* 4 words */
constexpr uint32_t kSpeedOptionCount = 4;

/* ---- the scene state block ---- */

/* FUN_09a2d908(): clears the whole scene state block. Returns what the engine's memset returns. */
void swap_ClearSceneModeState(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kSceneState, 0, sizeof(SceneState))); }
void sceneStateRegions(SwapCtx &, Regions &out) { out.push_back({kSceneState, sizeof(SceneState)}); }
SwapReg reg_ClearSceneModeState({"libduel_draw.ClearSceneModeState", MODULE, offsetOf(0x09A2D908), swap_ClearSceneModeState, false, sceneStateRegions});

/* FUN_09a2d91c(): the same code as FUN_09a2d908 at a second address. */
void swap_ResetSceneModeState(SwapCtx &x) { x.ret(x.callNid(nid::MemSet, kSceneState, 0, sizeof(SceneState))); }
SwapReg reg_ResetSceneModeState({"libduel_draw.ResetSceneModeState", MODULE, offsetOf(0x09A2D91C), swap_ResetSceneModeState, false, sceneStateRegions});

/* FUN_09a2db60(value, ...): unless unknown2C is set, calls the handler of the current handler record (if it has one) and returns its
 * answer; otherwise returns `value` (the first argument). Then, when the scene mode is 0 or more, raises the request flag of that number.
 * The handler gets the first argument, the handler table's address and the caller's other argument registers unchanged. */
void swap_RunSceneModeHandler(SwapCtx &x) {
    const uint32_t a0 = x.arg(0), a2 = x.arg(2), a3 = x.arg(3), a4 = x.arg(4), a5 = x.arg(5), a6 = x.arg(6), a7 = x.arg(7);
    uint32_t result = a0;
    const SceneState &state = x.at<SceneState>(kSceneState);
    if (state.unknown2C == 0) {
        const uint32_t handler = x.at<SceneModeHandler>(kSceneModeHandlers + state.handlerIndex * sizeof(SceneModeHandler)).handler;
        if (handler != 0) result = x.callAddr(handler, a0, kSceneModeHandlers, a2, a3, a4, a5, a6, a7);
    }
    const int32_t mode = x.at<SceneState>(kSceneState).mode;   /* read again: the handler may change it */
    if (mode >= 0) x.callNid(nid::SetRequestFlag, (uint32_t)mode);
    x.ret(result);
}
SwapReg reg_RunSceneModeHandler({"libduel_draw.RunSceneModeHandler", MODULE, offsetOf(0x09A2DB60), swap_RunSceneModeHandler});

/* FUN_09a2df00(): sets drawing options 0..2 and clears unknown30 of the scene state. Returns the bits that were set before. */
void swap_SetSceneDrawBitsClear30(SwapCtx &x) {
    const uint32_t before = x.callLocal(fn::SetDrawFlags, kSceneDrawBits, (uint32_t)kDrawFlagsSet);
    x.at<SceneState>(kSceneState).unknown30 = 0;
    x.ret(before);
}
void drawBitsAnd30Regions(SwapCtx &, Regions &out) {
    out.push_back({kDrawFlagsWord, 4});
    out.push_back({kSceneState + (uint32_t)offsetof(SceneState, unknown30), 4});
}
SwapReg reg_SetSceneDrawBitsClear30({"libduel_draw.SetSceneDrawBitsClear30", MODULE, offsetOf(0x09A2DF00), swap_SetSceneDrawBitsClear30, false, drawBitsAnd30Regions});

/* FUN_09a2e4c0(): clears drawing options 0..2; returns the bits that were set before. */
void swap_ClearSceneDrawBits(SwapCtx &x) { x.ret(x.callLocal(fn::SetDrawFlags, kSceneDrawBits, (uint32_t)kDrawFlagsClear)); }
void drawFlagsWordRegions(SwapCtx &, Regions &out) { out.push_back({kDrawFlagsWord, 4}); }
SwapReg reg_ClearSceneDrawBits({"libduel_draw.ClearSceneDrawBits", MODULE, offsetOf(0x09A2E4C0), swap_ClearSceneDrawBits, false, drawFlagsWordRegions});

/* FUN_09a2e9ec(): sets drawing options 0..2; returns the bits that were set before. */
void swap_SetSceneDrawBits(SwapCtx &x) { x.ret(x.callLocal(fn::SetDrawFlags, kSceneDrawBits, (uint32_t)kDrawFlagsSet)); }
SwapReg reg_SetSceneDrawBits({"libduel_draw.SetSceneDrawBits", MODULE, offsetOf(0x09A2E9EC), swap_SetSceneDrawBits, false, drawFlagsWordRegions});

/* FUN_09a2e6cc(): puts the scene step back to 0 and starts a 16-frame fade out to black. Starts a fade, so not verifiable. */
void swap_ResetSceneStepFadeOut(SwapCtx &x) {
    x.at<SceneState>(kSceneState).step = kSceneStepFirst;
    x.ret(x.callNid(nid::FadeTo, kFadeModeOut, kFadeColourBlack, kFadeFrames));
}
SwapReg reg_ResetSceneStepFadeOut({"libduel_draw.ResetSceneStepFadeOut", MODULE, offsetOf(0x09A2E6CC), swap_ResetSceneStepFadeOut});

/* FUN_09a2ed20(): the pad state the scene reads: the engine's, or (while kSceneInputBlocked is set) a freshly cleared blank one. */
void swap_GetSceneInput(SwapCtx &x) {
    if (x.at<uint32_t>(kSceneInputBlocked) != 0) {
        x.callNid(nid::MemSet, kBlankPadState, 0, kBlankPadStateBytes);
        x.ret(kBlankPadState);
        return;
    }
    x.ret(x.callNidKeepRegs(nid::GetInput));   /* the original reaches it with the caller's registers */
}
void blankPadRegions(SwapCtx &, Regions &out) { out.push_back({kBlankPadState, kBlankPadStateBytes}); }
SwapReg reg_GetSceneInput({"libduel_draw.GetSceneInput", MODULE, offsetOf(0x09A2ED20), swap_GetSceneInput, false, blankPadRegions});

/* FUN_09a2ee2c(): frees the scene window's items and closes it. */
void swap_ClearSceneWindow(SwapCtx &x) { x.ret(x.callNid(nid::ClearWindow, kSceneWindow)); }
SwapReg reg_ClearSceneWindow({"libduel_draw.ClearSceneWindow", MODULE, offsetOf(0x09A2EE2C), swap_ClearSceneWindow});

/* FUN_09a2ee38(cursor): draws the scene window onto the display list; returns the new cursor. */
void swap_DrawSceneWindow(SwapCtx &x) {
    const uint32_t cursor = x.arg(0);
    GuestStack cell(x, 16);
    x.at<uint32_t>(cell.addr()) = cursor;
    x.callNid(nid::DrawWindow, cell.addr(), kSceneWindow);
    x.ret(x.at<uint32_t>(cell.addr()));
}
SwapReg reg_DrawSceneWindow({"libduel_draw.DrawSceneWindow", MODULE, offsetOf(0x09A2EE38), swap_DrawSceneWindow});

/* ---- drawing ---- */

/* FUN_09a2f888(_, request): records the board list with one card picture at (260, 45): texturing and alpha blending on, depth test off,
 * nearest filtering, opaque white. The first argument is not used. Returns what EndList returns. */
void swap_DrawCardPicturePanel(SwapCtx &x) {
    const uint32_t cardId = x.at<CardPictureRequest>(x.arg(1)).cardId;
    uint32_t cur = ehsys::BeginList(x, kBoardList);
    cur = ehsys::EnableState(x, cur, ehsys::kTexture2D);
    cur = ehsys::EnableState(x, cur, ehsys::kBlend);
    cur = ehsys::SetTextureFunction(x, cur, kTextureModulate, kTextureUseAlpha);
    cur = ehsys::SetTextureFilter(x, cur, kTextureFilterNearest, kTextureFilterNearest);
    cur = ehsys::SetBlend(x, cur, kBlendAdd, kBlendSourceAlpha, kBlendOneMinusSourceAlpha, 0, 0);
    cur = ehsys::DisableState(x, cur, ehsys::kDepthTest);
    cur = ehsys::SetColor(x, cur, kOpaqueWhite);
    cur = x.callNid(nid::DrawCardPicture, cur, (uint32_t)kCardPictureX, (uint32_t)kCardPictureY, cardId);
    x.ret(x.callNid(nid::EndList, cur));
}
SwapReg reg_DrawCardPicturePanel({"libduel_draw.DrawCardPicturePanel", MODULE, offsetOf(0x09A2F888), swap_DrawCardPicturePanel});

/* Texture = `width` x `height` pixels of the framebuffer starting at `address`; then the GPU reloads its textures. */
uint32_t useFramebufferTexture(SwapCtx &x, uint32_t cur, uint32_t width, uint32_t height, uint32_t address) {
    cur = ehsys::SetTextureMode(x, cur, kPixelFormat8888, 0, 0, 0);
    cur = x.callNid(nid::SetTextureImage, cur, 0, width, height, kFramebufferLinePixels, address);
    return x.callNid(nid::FlushTexture, cur);
}

/* FUN_09a37a78(cursor): the whole front framebuffer (512 x 512) becomes the texture; returns the new cursor. */
void swap_UseFramebufferAsTexture(SwapCtx &x) {
    const uint32_t cur = x.arg(0);
    const uint32_t framebuffer = x.callLocal(local_fn::GetFramebufferAddress, kFrontFramebuffer);
    x.ret(useFramebufferTexture(x, cur, kFramebufferLinePixels, kFramebufferLinePixels, framebuffer));
}
SwapReg reg_UseFramebufferAsTexture({"libduel_draw.UseFramebufferAsTexture", MODULE, offsetOf(0x09A37A78), swap_UseFramebufferAsTexture});

/* FUN_09a37ae4(cursor, x, y, width, height): the part of the front framebuffer from pixel (x, y), width x height, becomes the texture;
 * returns the new cursor. */
void swap_UseFramebufferRegionAsTexture(SwapCtx &x) {
    const uint32_t cur = x.arg(0), px = x.arg(1), py = x.arg(2), width = x.arg(3), height = x.arg(4);
    const uint32_t framebuffer = x.callLocal(local_fn::GetFramebufferAddress, kFrontFramebuffer);
    const uint32_t address = framebuffer + (py * kFramebufferLinePixels + px) * kFramebufferPixelBytes;
    x.ret(useFramebufferTexture(x, cur, width, height, address));
}
SwapReg reg_UseFramebufferRegionAsTexture({"libduel_draw.UseFramebufferRegionAsTexture", MODULE, offsetOf(0x09A37AE4), swap_UseFramebufferRegionAsTexture});

/* FUN_09a380b0(offset): the address `offset` bytes into graphics memory. */
void swap_GetEdramAddressAt(SwapCtx &x) {
    const uint32_t offset = x.arg(0);
    x.ret(x.callNidKeepRegs(nid::GetEdramAddress) + offset);   /* the original calls it with the offset still in r4 */
}
SwapReg reg_GetEdramAddressAt({"libduel_draw.GetEdramAddressAt", MODULE, offsetOf(0x09A380B0), swap_GetEdramAddressAt, true});

/* ---- matrices ---- */

/* FUN_09a380d8(out, in): out = the transpose of `in` with its translation removed (for a pure rotation, its inverse). Returns what the
 * final copy returns. (The original passes its second argument to the transpose without reloading it.) */
void swap_TransposeMatrixWithoutTranslation(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    GuestStack scratch(x, sizeof(Matrix4x4));
    const uint32_t matrix = scratch.addr();
    x.callNid(nid_more::TransposeMatrix4x4, matrix, input);
    x.callLocal(local_fn::StripMatrixTranslation, matrix, matrix);
    x.ret(x.callNid(nid::CopyMatrix4x4, output, matrix));
}
SwapReg reg_TransposeMatrixWithoutTranslation({"libduel_draw.TransposeMatrixWithoutTranslation", MODULE, offsetOf(0x09A380D8), swap_TransposeMatrixWithoutTranslation});

/* FUN_09a381c0(sx in f12, sy in f13, sz in f14): scales the selected GE matrix. Returns 0 (the engine call leaves r2 as the original's
 * clearing loop left it). */
void swap_ScaleCurrentMatrix(SwapCtx &x) {
    const float sx = x.c->f[12].f, sy = x.c->f[13].f, sz = x.c->f[14].f;
    GuestStack vector(x, 16);
    x.at<float>(vector.addr() + 0) = sx;
    x.at<float>(vector.addr() + 4) = sy;
    x.at<float>(vector.addr() + 8) = sz;
    x.c->r[2] = 0;
    x.ret(x.callNid(nid_more::ScaleCurrentMatrix, vector.addr()));
}
SwapReg reg_ScaleCurrentMatrix({"libduel_draw.ScaleCurrentMatrix", MODULE, offsetOf(0x09A381C0), swap_ScaleCurrentMatrix});

/* FUN_09a38204(tx in f12, ty in f13, tz in f14): translates the selected GE matrix. Returns 0, as FUN_09a381c0. */
void swap_TranslateCurrentMatrix(SwapCtx &x) {
    const float tx = x.c->f[12].f, ty = x.c->f[13].f, tz = x.c->f[14].f;
    GuestStack vector(x, 16);
    x.at<float>(vector.addr() + 0) = tx;
    x.at<float>(vector.addr() + 4) = ty;
    x.at<float>(vector.addr() + 8) = tz;
    x.c->r[2] = 0;
    x.ret(x.callNid(nid::Translate, vector.addr()));
}
SwapReg reg_TranslateCurrentMatrix({"libduel_draw.TranslateCurrentMatrix", MODULE, offsetOf(0x09A38204), swap_TranslateCurrentMatrix});

/* FUN_09a382bc(out): out = projection * view * model of the current GE matrices. Leaves the projection matrix selected. */
void swap_GetCurrentModelViewProjection(SwapCtx &x) {
    const uint32_t output = x.arg(0);
    GuestStack frame(x, 2 * sizeof(Matrix4x4));
    const uint32_t projection = frame.addr(), view = frame.addr() + sizeof(Matrix4x4);
    x.callNid(nid::MatrixMode, kMatrixView);
    x.callNid(nid::GetCurrentMatrix34, view);
    x.callNid(nid::MatrixMode, kMatrixProjection);
    x.callNid(nid::GetCurrentMatrix34, projection);
    x.ret(x.callLocal(local_fn::MultiplyModelViewProjection, output, view, projection));
}
SwapReg reg_GetCurrentModelViewProjection({"libduel_draw.GetCurrentModelViewProjection", MODULE, offsetOf(0x09A382BC), swap_GetCurrentModelViewProjection});

/* ---- sounds tied to an animation frame ----
 * The duel's animations call these every frame with their clock; `doneFlags`/`bit` remember that the sound was already handled, so it
 * happens once. A negative trigger frame means "no sound". The engine call gets the caller's registers unchanged (sound id in r4). */

/* FUN_09a38e5c(sound, clock, triggerFrame, doneFlags *, bit): plays the sound once the clock reaches the trigger frame; returns what
 * PlaySound returns then, else 0. */
void swap_PlaySoundAtFrame(SwapCtx &x) {
    const int32_t clock = (int32_t)x.arg(1), trigger = (int32_t)x.arg(2);
    const uint32_t doneFlags = x.arg(3), bit = x.arg(4);
    if (trigger < 0) { x.ret(0); return; }
    uint32_t &flags = x.at<uint32_t>(doneFlags);
    if ((flags & bit) != 0 || clock < trigger) { x.ret(0); return; }
    flags |= bit;
    x.ret(x.callNidKeepRegs(nid::PlaySound));
}
SwapReg reg_PlaySoundAtFrame({"libduel_draw.PlaySoundAtFrame", MODULE, offsetOf(0x09A38E5C), swap_PlaySoundAtFrame});

/* FUN_09a38eb4(sound, doneFlags *, bit; clock in f12, triggerFrame in f13): the same with a float clock. */
void swap_PlaySoundAtFrameF(SwapCtx &x) {
    const float clock = x.c->f[12].f, trigger = x.c->f[13].f;
    const uint32_t doneFlags = x.arg(1), bit = x.arg(2);
    if (trigger < 0.0f) { x.ret(0); return; }
    uint32_t &flags = x.at<uint32_t>(doneFlags);
    if ((flags & bit) != 0 || !(clock >= trigger)) { x.ret(0); return; }   /* a NaN clock or trigger does not play */
    flags |= bit;
    x.ret(x.callNidKeepRegs(nid::PlaySound));
}
SwapReg reg_PlaySoundAtFrameF({"libduel_draw.PlaySoundAtFrameF", MODULE, offsetOf(0x09A38EB4), swap_PlaySoundAtFrameF});

/* FUN_09a38f98(sound, clock, triggerFrame, doneFlags *, bit): stops the sound once the clock reaches the trigger frame (the engine's sound
 * stop, BOOT's MusicStop); returns what it returns then, else 0. */
void swap_StopSoundAtFrame(SwapCtx &x) {
    const int32_t clock = (int32_t)x.arg(1), trigger = (int32_t)x.arg(2);
    const uint32_t doneFlags = x.arg(3), bit = x.arg(4);
    if (trigger < 0) { x.ret(0); return; }
    uint32_t &flags = x.at<uint32_t>(doneFlags);
    if ((flags & bit) != 0 || clock < trigger) { x.ret(0); return; }
    flags |= bit;
    x.ret(x.callNidKeepRegs(nid::StopSoundScene));
}
SwapReg reg_StopSoundAtFrame({"libduel_draw.StopSoundAtFrame", MODULE, offsetOf(0x09A38F98), swap_StopSoundAtFrame});

/* ---- values by duel speed ---- */

/* FUN_09a390fc(): the float of kSpeedFloats for the current duel speed option, in f0. The original copies the table to its stack and
 * leaves r2 pointing at the entry's stack slot minus 16; that is reproduced. (Indexes outside 0..3 would read the original's stack.) */
void swap_GetDuelSpeedFloat(SwapCtx &x) {
    const uint32_t stackEntry = x.c->r[29];
    const uint32_t index = x.callNidKeepRegs(nid::GetDuelSpeedOptionIndex);
    x.c->f[0].f = x.at<float>(kSpeedFloats + index * 4u);
    x.ret(stackEntry - 32u + index * 4u);
}
SwapReg reg_GetDuelSpeedFloat({"libduel_draw.GetDuelSpeedFloat", MODULE, offsetOf(0x09A390FC), swap_GetDuelSpeedFloat, true, nullptr, Swap::InF0});

/* FUN_09a39150(): the word of kSpeedWords for the current duel speed option. (Indexes outside 0..3 would read the original's stack.) */
void swap_GetDuelSpeedWord(SwapCtx &x) {
    const uint32_t index = x.callNidKeepRegs(nid::GetDuelSpeedOptionIndex);
    x.ret(x.at<uint32_t>(kSpeedWords + index * 4u));
}
SwapReg reg_GetDuelSpeedWord({"libduel_draw.GetDuelSpeedWord", MODULE, offsetOf(0x09A39150), swap_GetDuelSpeedWord, true});

static_assert(kSpeedWords == kSpeedFloats + kSpeedOptionCount * 4, "the two speed tables follow each other");

}  // namespace
