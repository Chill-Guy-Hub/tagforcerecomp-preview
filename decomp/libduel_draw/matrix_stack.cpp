/* libduel_draw: save, restore, and transform the duel's four GE matrix stacks. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

/* FUN_09a3844c(): restores the prior projection parameters and selects the model stack. */
static void swap_RestoreSavedProjection(SwapCtx &x) {
    const ProjectionParameters &saved = x.at<ProjectionParameters>(x.addr(offsetOf(kProjectionParameters)));
    x.c->r[4] = 0;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.callNidKeepRegs(ehsys::nid::PopMatrixStack);
    x.c->f[12].f = saved.fieldOfView;
    x.c->f[13].f = saved.aspect;
    x.c->f[14].f = saved.nearPlane;
    x.c->f[15].f = saved.farPlane;
    x.callNidKeepRegs(ehsys::nid::SetPerspectiveProjection);
    x.c->r[4] = 2;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
}
static SwapReg reg_RestoreSavedProjection({"libduel_draw.RestoreSavedProjection", MODULE, offsetOf(0x09A3844C), swap_RestoreSavedProjection});

/* FUN_09a3849c(out, input): removes translation and fixes the homogeneous row. */
static void swap_StripMatrixTranslation(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    GuestStack frame(x, 80);
    const uint32_t temporary = frame.addr() + 16;
    x.callNid(ehsys::nid::CopyMatrix4x4, temporary, input);
    Matrix4x4Rows &matrix = x.at<Matrix4x4Rows>(temporary);
    x.c->r[4] = temporary + offsetof(Matrix4x4Rows, row3);
    x.c->f[12].f = 0.0f;
    x.c->f[13].f = 0.0f;
    x.c->f[14].f = 0.0f;
    x.c->f[15].f = 1.0f;
    x.callNidKeepRegs(ehsys::nid::SetVector4);
    matrix.row0[3] = 0.0f;
    matrix.row1[3] = 0.0f;
    matrix.row2[3] = 0.0f;
    x.callNid(ehsys::nid::CopyMatrix4x4, output, temporary);
}
static SwapReg reg_StripMatrixTranslation({"libduel_draw.StripMatrixTranslation", MODULE, offsetOf(0x09A3849C), swap_StripMatrixTranslation});

/* FUN_09a384f8(): push identity matrices for projection, view, texture, and model. */
static void swap_PushIdentityMatrices(SwapCtx &x) {
    for (uint32_t mode : {0u, 1u, 3u, 2u}) {
        x.c->r[4] = mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PushMatrixStack);
        x.callNidKeepRegs(ehsys::nid::LoadIdentity);
    }
}
static SwapReg reg_PushIdentityMatrices({"libduel_draw.PushIdentityMatrices", MODULE, offsetOf(0x09A384F8), swap_PushIdentityMatrices});

/* FUN_09a3856c(): pop one level from each of the four GE matrix stacks. */
static void swap_PopAllMatrixStacks(SwapCtx &x) {
    for (uint32_t mode : {0u, 1u, 3u, 2u}) {
        x.c->r[4] = mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PopMatrixStack);
    }
}
static SwapReg reg_PopAllMatrixStacks({"libduel_draw.PopAllMatrixStacks", MODULE, offsetOf(0x09A3856C), swap_PopAllMatrixStacks});

/* FUN_09a385c0(): copy the four active GE matrices and projection parameters into module state. */
static void swap_SaveDuelMatrices(SwapCtx &x) {
    const uint32_t modes[] = {0, 1, 3, 2};
    const uint32_t matrixOffsets[] = {
        offsetof(DuelMatrixSnapshot, projection), offsetof(DuelMatrixSnapshot, view),
        offsetof(DuelMatrixSnapshot, texture), offsetof(DuelMatrixSnapshot, model)
    };
    const uint32_t snapshot = x.addr(offsetOf(kSavedDuelMatrices));
    for (uint32_t i = 0; i < 4; ++i) {
        x.c->r[4] = modes[i];
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNid(ehsys::nid::GetCurrentMatrix34, snapshot + matrixOffsets[i]);
    }
    const uint32_t parameters = x.addr(offsetOf(kSavedDuelMatrices)) + offsetof(DuelMatrixSnapshot, projectionParameters);
    x.callNid(ehsys::nid::GetPerspectiveParameters, parameters, parameters + 4, parameters + 8, parameters + 12);
}
static SwapReg reg_SaveDuelMatrices({"libduel_draw.SaveDuelMatrices", MODULE, offsetOf(0x09A385C0), swap_SaveDuelMatrices});

/* FUN_09a3863c(): push the current stacks, then load the saved matrix for each mode. */
static void swap_PushSavedDuelMatrices(SwapCtx &x) {
    const uint32_t matrices = x.addr(offsetOf(kSavedDuelMatrices));
    const uint32_t modes[] = {0, 1, 3, 2};
    const uint32_t matrixOffsets[] = {
        offsetof(DuelMatrixSnapshot, projection), offsetof(DuelMatrixSnapshot, view),
        offsetof(DuelMatrixSnapshot, texture), offsetof(DuelMatrixSnapshot, model)
    };
    for (uint32_t i = 0; i < 4; ++i) {
        x.c->r[4] = modes[i];
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PushMatrixStack);
        x.callNid(ehsys::nid::SetCurrentMatrix34, matrices + matrixOffsets[i]);
    }
}
static SwapReg reg_PushSavedDuelMatrices({"libduel_draw.PushSavedDuelMatrices", MODULE, offsetOf(0x09A3863C), swap_PushSavedDuelMatrices});

}  // namespace
