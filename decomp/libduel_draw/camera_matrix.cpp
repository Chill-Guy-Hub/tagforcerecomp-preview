/* libduel_draw: camera projection, saved matrix stacks, and rotation helpers. */
#include "../common/ehsys.h"
#include "../common/swap.h"
#include "draw_data.h"

#define MODULE "libduel_draw"

namespace {
using namespace duel_draw;

/* FUN_09a3844c(): rebuilds the projection matrix from its four saved parameters. */
static void swap_RestoreProjection(SwapCtx &x) {
    const ProjectionParameters parameters = x.at<ProjectionParameters>(kProjectionParameters);
    x.c->r[4] = 0;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
    x.callNidKeepRegs(ehsys::nid::LoadIdentity);
    x.c->f[12].f = parameters.fieldOfView;
    x.c->f[13].f = parameters.aspect;
    x.c->f[14].f = parameters.nearPlane;
    x.c->f[15].f = parameters.farPlane;
    x.callNidKeepRegs(ehsys::nid::SetPerspectiveProjection);
    x.c->r[4] = 2;
    x.callNidKeepRegs(ehsys::nid::MatrixMode);
}
static SwapReg reg_RestoreProjection({"libduel_draw.RestoreProjection", MODULE, offsetOf(0x09A3844C), swap_RestoreProjection});

/* FUN_09a3849c(out, matrix): removes translation and restores the homogeneous row. */
static void swap_StripMatrixTranslation(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    GuestStack scratch(x, sizeof(Matrix4x4));
    const uint32_t stripped = scratch.addr();
    x.callNid(ehsys::nid::CopyMatrix4x4, stripped, input);
    Matrix4x4 &matrix = x.at<Matrix4x4>(stripped);
    matrix.values[3] = 0.0f;
    matrix.values[7] = 0.0f;
    matrix.values[11] = 0.0f;
    matrix.values[12] = 0.0f;
    matrix.values[13] = 0.0f;
    matrix.values[14] = 0.0f;
    matrix.values[15] = 1.0f;
    x.callNid(ehsys::nid::CopyMatrix4x4, output, stripped);
}
static SwapReg reg_StripMatrixTranslation({"libduel_draw.StripMatrixTranslation", MODULE, offsetOf(0x09A3849C), swap_StripMatrixTranslation});

/* FUN_09a384f8(): pushes and resets all four GE matrix stacks. */
static void swap_PushIdentityMatrices(SwapCtx &x) {
    constexpr uint32_t modes[] = {0, 1, 3, 2};
    for (uint32_t mode : modes) {
        x.c->r[4] = mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PushMatrixStack);
        x.callNidKeepRegs(ehsys::nid::LoadIdentity);
    }
}
static SwapReg reg_PushIdentityMatrices({"libduel_draw.PushIdentityMatrices", MODULE, offsetOf(0x09A384F8), swap_PushIdentityMatrices});

/* FUN_09a3856c(): pops each GE matrix stack. */
static void swap_PopAllMatrixStacks(SwapCtx &x) {
    constexpr uint32_t modes[] = {0, 1, 3, 2};
    for (uint32_t mode : modes) {
        x.c->r[4] = mode;
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PopMatrixStack);
    }
}
static SwapReg reg_PopAllMatrixStacks({"libduel_draw.PopAllMatrixStacks", MODULE, offsetOf(0x09A3856C), swap_PopAllMatrixStacks});

/* FUN_09a385c0(): snapshots the projection, view, texture and model matrices plus projection settings. */
static void swap_SaveCameraMatrices(SwapCtx &x) {
    constexpr uint32_t modes[] = {0, 1, 3, 2};
    for (uint32_t index = 0; index < 4; ++index) {
        x.c->r[4] = modes[index];
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.c->r[4] = kSavedCameraMatrices + index * sizeof(Matrix4x4);
        x.callNidKeepRegs(ehsys::nid::GetCurrentMatrix34);
    }
    x.c->r[4] = kSavedProjectionParameters;
    x.c->r[5] = kSavedProjectionParameters + sizeof(float);
    x.c->r[6] = kSavedProjectionParameters + 2 * sizeof(float);
    x.c->r[7] = kSavedProjectionParameters + 3 * sizeof(float);
    x.callNidKeepRegs(ehsys::nid::GetPerspectiveParameters);
}
static SwapReg reg_SaveCameraMatrices({"libduel_draw.SaveCameraMatrices", MODULE, offsetOf(0x09A385C0), swap_SaveCameraMatrices});

/* FUN_09a3863c(): pushes each saved matrix onto its GE stack. */
static void swap_PushSavedCameraMatrices(SwapCtx &x) {
    constexpr uint32_t modes[] = {0, 1, 3, 2};
    for (uint32_t index = 0; index < 4; ++index) {
        x.c->r[4] = modes[index];
        x.callNidKeepRegs(ehsys::nid::MatrixMode);
        x.callNidKeepRegs(ehsys::nid::PushMatrixStack);
        x.c->r[4] = kSavedCameraMatrices + index * sizeof(Matrix4x4);
        x.callNidKeepRegs(ehsys::nid::SetCurrentMatrix34);
    }
}
static SwapReg reg_PushSavedCameraMatrices({"libduel_draw.PushSavedCameraMatrices", MODULE, offsetOf(0x09A3863C), swap_PushSavedCameraMatrices});

/* FUN_09a387e8(out, matrix, angle): post-multiplies a 3x3 matrix by an X rotation. */
static void swap_MultiplyMatrix3ByRotationX(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    const uint32_t angle = x.c->f[12].u;
    GuestStack scratch(x, sizeof(Matrix3x3));
    const uint32_t rotation = scratch.addr();
    x.c->r[4] = rotation;
    x.callNidKeepRegs(ehsys::nid::Matrix3IdentityNarrow);
    x.c->r[4] = rotation;
    x.c->r[5] = rotation;
    x.c->f[12].u = angle;
    x.callNidKeepRegs(ehsys::nid::Matrix3RotateX);
    x.c->r[4] = output;
    x.c->r[5] = input;
    x.c->r[6] = rotation;
    x.callNidKeepRegs(ehsys::nid::MultiplyMatrices3x3);
}
static SwapReg reg_MultiplyMatrix3ByRotationX({"libduel_draw.MultiplyMatrix3ByRotationX", MODULE, offsetOf(0x09A387E8), swap_MultiplyMatrix3ByRotationX});

/* FUN_09a38848(out, matrix, angle): post-multiplies a 4x4 matrix by an X rotation. */
static void swap_MultiplyMatrix4ByRotationX(SwapCtx &x) {
    const uint32_t output = x.arg(0), input = x.arg(1);
    const uint32_t angle = x.c->f[12].u;
    GuestStack scratch(x, sizeof(Matrix4x4));
    const uint32_t rotation = scratch.addr();
    x.c->r[4] = rotation;
    x.callNidKeepRegs(ehsys::nid::Matrix4Identity);
    x.c->r[4] = rotation;
    x.c->r[5] = rotation;
    x.c->f[12].u = angle;
    x.callNidKeepRegs(ehsys::nid::Matrix4RotateX);
    x.c->r[4] = output;
    x.c->r[5] = input;
    x.c->r[6] = rotation;
    x.callNidKeepRegs(ehsys::nid::MultiplyMatrices4x4);
}
static SwapReg reg_MultiplyMatrix4ByRotationX({"libduel_draw.MultiplyMatrix4ByRotationX", MODULE, offsetOf(0x09A38848), swap_MultiplyMatrix4ByRotationX});

}  // namespace
