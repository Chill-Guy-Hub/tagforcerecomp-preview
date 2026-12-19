/* EU life-point requests and field utilities; keep native helper boundaries. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t LifePointRequest = 0xCCEF4, RemoveDeckDescriptor = 0xDF934, AddHandDescriptor = 0xE9E0C;
constexpr uint32_t WalkSlotEffects = 0xDB2D4, MinimumCallback = 0xDF294, ClearSlotEffects = 0xD8E90;
constexpr uint32_t CountType = 0xE1E80, CountField = 0xE367C;
}
constexpr uint32_t kScratchFrame = 32, kScratchOffset = 28, kInitialMinimum = 0x10000;

template<uint32_t Gain> void requestLP(SwapCtx &x) {
    x.ret(contextCall(x, fn::LifePointRequest, Gain, x.arg(1), x.arg(2), x.arg(3)));
}
SwapReg reg_RequestLifeGain({"libduel_eng.RequestLifePointGain", MODULE, 0xCD500, requestLP<1>});
SwapReg reg_RequestLifeLoss({"libduel_eng.RequestLifePointLoss", MODULE, 0xCD508, requestLP<0>});

/* A successful native removal supplies a descriptor to the hand endpoint. */
void swap_DrawOneDescriptor(SwapCtx &x) {
    const uint32_t player = x.arg(0);
    GuestStack frame(x, kScratchFrame);
    const uint32_t descriptor = frame.addr() + kScratchOffset;
    const uint32_t removed = contextCall(x, fn::RemoveDeckDescriptor, player, 0, descriptor, x.arg(3));
    if (removed == 0)
        return;

    // Forward the descriptor written by removal and its live trailing arguments.
    x.ret(contextCall(x, fn::AddHandDescriptor, player, descriptor, x.arg(2), x.arg(3)));
}
SwapReg reg_DrawOneDescriptor({"libduel_eng.DrawOneDescriptor", MODULE, 0xDFAD0, swap_DrawOneDescriptor});

/* Use the native 1130 callback address, starting accumulator at 0x10000. */
void swap_ReadSlot1130Minimum(SwapCtx &x) {
    GuestStack frame(x, kScratchFrame);
    const uint32_t output = frame.addr() + kScratchOffset;
    x.at<uint32_t>(output) = kInitialMinimum;
    x.ret(kInitialMinimum);
    contextCall(x, fn::WalkSlotEffects, x.arg(0), x.arg(1), x.addr(fn::MinimumCallback), output);
    x.ret(x.at<uint16_t>(output));
}
SwapReg reg_ReadSlot1130Minimum({"libduel_eng.ReadSlot1130Minimum", MODULE,
    0xDF2C8, swap_ReadSlot1130Minimum});

/* Release linked effects before clearing the field slot's native 20 bytes. */
void swap_ClearFieldSlot(SwapCtx &x) {
    const uint32_t slot = x.arg(0);
    GuestStack frame(x, 16);
    contextCall(x, fn::ClearSlotEffects, slot, x.arg(1), x.arg(2), x.arg(3));
    x.ret(contextCall(x, context_fn::ClearBytes, slot, kFieldCardSlotStride, x.arg(2), x.arg(3)));
}
SwapReg reg_ClearFieldSlot({"libduel_eng.ClearFieldSlot", MODULE, 0xE0620, swap_ClearFieldSlot});

void swap_CountFieldType(SwapCtx &x) {
    x.ret(contextCall(x, fn::CountType, x.arg(0), x.arg(1), 0xFFFFFFFFu, x.arg(3)));
}
SwapReg reg_CountFieldType({"libduel_eng.CountFieldType", MODULE, 0xE1F58, swap_CountFieldType});
void swap_CountAllFieldCards(SwapCtx &x) {
    x.ret(contextCall(x, fn::CountField, x.arg(0), 0, 0, 1));
}
SwapReg reg_CountAllFieldCards({"libduel_eng.CountAllFieldCards", MODULE, 0xE366C, swap_CountAllFieldCards});
} // namespace
