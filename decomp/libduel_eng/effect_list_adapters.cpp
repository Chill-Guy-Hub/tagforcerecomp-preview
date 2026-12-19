/* EU effect list adapters. Keep the existing linked-list search/count entry points. */
#include "effect_context.h"

namespace {


using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kSourceQuery = 0xD9A5C, kFindEntry = 0xDAAC8;
constexpr uint32_t kCountEntries = 0xDAC0C, kCountByKind = 0xDAC5C, kCountByValue = 0xDACB4;
constexpr uint32_t kListHeadOffset = 0x11045A, kSlotHeadOffset = 0x10E526;
constexpr uint32_t kEffectEntryKindOffset = 0x110C5A;
constexpr uint32_t kNoEffectValue = 0xFFFFFFFFu;

uint32_t slotHeadAddress(SwapCtx &x) {
    return x.addr(kSlotHeadOffset) + (x.arg(0) & 1u)*kPlayerRecordStride + x.arg(1)*kFieldCardSlotStride;
}
uint32_t listHeadAddress(SwapCtx &x) { return x.addr(kListHeadOffset) + x.arg(0)*4; }
/* Source query tail adapters differ only in mode, with a4/a5 cleared. */
template<uint32_t Mode> void querySlotSource(SwapCtx &x) {
    const uint32_t head = slotHeadAddress(x);
    x.ret(head);
    x.ret(x.callLocal(kSourceQuery, x.arg(0), x.at<uint16_t>(head), x.arg(2), Mode, 0, 0, x.arg(6), x.arg(7)));
}
SwapReg reg_CountSlotSources({"libduel_eng.CountSlotEffectSources", MODULE, 0xD9C20, querySlotSource<0>});
SwapReg reg_QuerySlotAffected({"libduel_eng.QuerySlotEffectSourceMode1", MODULE, 0xD9CB8, querySlotSource<1>});

/* The two filtered count endpoints receive the original fourth argument as
 * their third; the plain endpoint preserves the original third register. */
template<uint32_t Fn> void countSlotEntries(SwapCtx &x) {
    const uint32_t head = slotHeadAddress(x);
    x.ret(head);
    const uint32_t effectCode = x.arg(2);
    const uint32_t filter = Fn == kCountEntries ? effectCode : x.arg(3);
    x.ret(duel_eng::callWithThreeArguments(x, Fn, x.at<uint16_t>(head), effectCode, filter));
}
SwapReg reg_CountSlotEntries({"libduel_eng.CountFieldSlotEffectEntries", MODULE, 0xDAD10, countSlotEntries<kCountEntries>});
SwapReg reg_CountSlotByKind({"libduel_eng.CountFieldSlotEffectsByKind", MODULE, 0xDAD48, countSlotEntries<kCountByKind>});
SwapReg reg_CountSlotByValue({"libduel_eng.CountFieldSlotEffectsByValue", MODULE, 0xDAD84, countSlotEntries<kCountByValue>});

uint32_t effectValue(SwapCtx &x, uint32_t head) {
    const uint32_t entry = duel_eng::callWithThreeArguments(x, kFindEntry, head, x.arg(1), x.arg(2));
    return entry ? x.at<uint16_t>(entry+4) : kNoEffectValue;
}
void swap_ReadCardEffectValue(SwapCtx &x) {
    GuestStack frame(x, 16);
    x.ret(effectValue(x, x.at<uint16_t>(x.arg(0)+10)));
}
SwapReg reg_ReadCardEffectValue({"libduel_eng.ReadCardEffectValue", MODULE, 0xDB1A8, swap_ReadCardEffectValue});
void swap_HasListEffect(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t address = listHeadAddress(x);
    x.ret(address);
    x.ret(duel_eng::callWithThreeArguments(x, kFindEntry, x.at<uint16_t>(address), x.arg(1), x.arg(2)) != 0);
}
SwapReg reg_HasListEffect({"libduel_eng.HasIndexedListEffect", MODULE, 0xDB1D0, swap_HasListEffect});
void swap_ReadListEffectValue(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t address = listHeadAddress(x);
    x.ret(address);
    x.ret(effectValue(x, x.at<uint16_t>(address)));
}
SwapReg reg_ReadListEffectValue({"libduel_eng.ReadIndexedListEffectValue", MODULE, 0xDB200, swap_ReadListEffectValue});
void swap_CountListEffects(SwapCtx &x) {
    const uint32_t address = listHeadAddress(x);
    x.ret(address);
    x.ret(duel_eng::callWithThreeArguments(x, kCountEntries, x.at<uint16_t>(address), x.arg(1), x.arg(2)));
}
SwapReg reg_CountListEffects({"libduel_eng.CountIndexedListEffects", MODULE, 0xDB238, swap_CountListEffects});

/* Native allocator search starts at 1; kind zero denotes an unused entry.
 * No capacity check is present in the original; caller establishes availability. */
void swap_FindUnusedEffectEntry(SwapCtx &x) {
    uint32_t index = 1;
    while (x.at<uint8_t>(x.addr(kEffectEntryKindOffset) + index*8) & 0xFu) ++index;
    x.ret(index);
}
SwapReg reg_FindUnusedEffectEntry({"libduel_eng.FindUnusedEffectEntry", MODULE, 0xD8AB0, swap_FindUnusedEffectEntry});
} // namespace
