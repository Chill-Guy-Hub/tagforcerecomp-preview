/* EU movement request wrappers; a returned mask is not completed movement. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t Move = 0xC9D80, Alternate = 0xCA0CC;
constexpr uint32_t Destruction = 0xCA0C0, DestructionGate = 0xE8290;
}
constexpr uint32_t kGraveyardDestination = 14, kDestructionMode = 2;
constexpr uint32_t kMode1000 = 0x1000, kModeHigh = 0x800000;

uint32_t maskFor(uint32_t side, uint32_t slot) {
    return 1u << ((16u * side + slot) & 31u);
}
void swap_RequestDestructionMask(SwapCtx &x) {
    x.ret(contextCall(x, fn::Move, x.arg(0), x.arg(1), kGraveyardDestination, kDestructionMode));
}
SwapReg reg_RequestDestructionMask({"libduel_eng.RequestDestructionMask", MODULE,
    fn::Destruction, swap_RequestDestructionMask});

/* The alternate endpoint takes caller-side XOR and a mask in a2. */
void swap_RequestAlternateSingleSlot(SwapCtx &x) {
    const uint32_t side = x.arg(0), mask = maskFor(side, x.arg(1));
    GuestStack frame(x, 16);
    x.ret(1);
    x.ret((contextCall(x, fn::Alternate, side ^ x.arg(2), x.arg(3), mask, x.arg(3)) & mask) != 0);
}
SwapReg reg_RequestAlternateSingleSlot({"libduel_eng.RequestAlternateSingleSlot", MODULE,
    0xCA12C, swap_RequestAlternateSingleSlot});

/* Shared single-slot wrappers: preserve a3 only for destination 15. */
void requestSlot(SwapCtx &x, uint32_t destination, uint32_t mode) {
    const uint32_t requested = maskFor(x.arg(1), x.arg(2));
    GuestStack frame(x, 16);
    x.ret(1);
    const uint32_t accepted = contextCall(x, fn::Move, x.arg(0), requested, destination, mode);
    x.ret((accepted & requested) != 0);
}

void requestBanished(SwapCtx &x) { requestSlot(x, 15, x.arg(3)); }
void requestHand(SwapCtx &x) { requestSlot(x, 11, 0); }
void requestDeckTop(SwapCtx &x) { requestSlot(x, 13, 0); }
void requestDeckTopHigh(SwapCtx &x) { requestSlot(x, 13, kModeHigh); }
void requestGraveyard1000(SwapCtx &x) { requestSlot(x, kGraveyardDestination, kMode1000); }
void requestGraveyard(SwapCtx &x) { requestSlot(x, kGraveyardDestination, 0); }

SwapReg reg_RequestSlot15({"libduel_eng.RequestSingleSlotDestination15", MODULE, 0xCA378, requestBanished});
SwapReg reg_RequestSlot11({"libduel_eng.RequestSingleSlotDestination11", MODULE, 0xCA534, requestHand});
SwapReg reg_RequestSlot13({"libduel_eng.RequestSingleSlotDestination13", MODULE, 0xCA608, requestDeckTop});
SwapReg reg_RequestSlot13High({"libduel_eng.RequestSingleSlotDestination13ModeHigh", MODULE, 0xCA64C, requestDeckTopHigh});
SwapReg reg_RequestSlot14Mode1000({"libduel_eng.RequestSingleSlotDestination14Mode1000", MODULE, 0xCA854, requestGraveyard1000});
SwapReg reg_RequestSlot14({"libduel_eng.RequestSingleSlotDestination14", MODULE, 0xCA94C, requestGraveyard});

/* Unlike the Boolean wrappers, retain the intersection itself. */
void swap_RequestMask14Mode1000(SwapCtx &x) {
    const uint32_t mask = x.arg(1);
    GuestStack frame(x, 16);
    x.ret(contextCall(x, fn::Move, x.arg(0), mask, kGraveyardDestination, kMode1000) & mask);
}
SwapReg reg_RequestMask14Mode1000({"libduel_eng.RequestMaskDestination14Mode1000", MODULE,
    0xCA898, swap_RequestMask14Mode1000});

void swap_RequestSingleFieldSlotDestruction(SwapCtx &x) {
    const uint32_t caller = x.arg(0), side = x.arg(1), slot = x.arg(2);
    GuestStack frame(x, 16);
    if (!contextCall(x, fn::DestructionGate, caller, side, slot, 1)) {
        x.ret(0);
        return;
    }
    const uint32_t mask = maskFor(side, slot);
    x.ret(1);
    x.ret((contextCall(x, fn::Destruction, caller, mask, x.arg(2), x.arg(3)) & mask) != 0);
}
SwapReg reg_RequestSingleFieldSlotDestruction({"libduel_eng.RequestSingleFieldSlotDestruction", MODULE,
    0xCA1AC, swap_RequestSingleFieldSlotDestruction});
} // namespace
