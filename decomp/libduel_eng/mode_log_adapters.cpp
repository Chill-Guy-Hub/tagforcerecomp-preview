/* EU mode, log and Deck-setup adapters; preserve native width and pointer semantics. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kModeBits = 0x110444, kRequestState = 0x10D8CC;
constexpr uint32_t kLogSeekValue = 0x111CB4, kRequestSeekValue = 0x10D0C4, kSeek = 0xD65C0;
constexpr uint32_t kRangeWord = 0x10D8E0, kPlayerWord2C = 0x10E518;
constexpr uint32_t kLogMode = 0x112804, kLogCursor = 0x112808, kLogPointer = 0x11280C;
constexpr uint32_t kDeckBufferBase = 0x10C080, kDeckBufferOffset = 20, kDeckBufferSize = 264;
constexpr uint32_t kCopyBytes = 0xF7650, kDeckStartState = 0x112284, kStartFromState = 0x45ED8, kStartDefault = 0x45CF4;
void swap_SetDuelModeFlag(SwapCtx &x) {
    const uint32_t mask = 1u << (x.arg(0)&31u);
    auto &flags = x.at<uint32_t>(x.addr(kModeBits));
    if (x.arg(1)) flags |= mask;
    else flags &= ~mask;
}
SwapReg reg_SetDuelModeFlag({"libduel_eng.SetDuelModeFlag", MODULE, 0xD7F84, swap_SetDuelModeFlag});
void swap_SeekLogIfRequestMatches(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t value = x.at<uint32_t>(x.addr(kLogSeekValue));
    if (value == x.at<uint16_t>(x.addr(kRequestSeekValue)))
        duel_eng::contextCall(x, kSeek, value, x.arg(1), x.arg(2), x.arg(3));
    x.at<uint32_t>(x.addr(kRequestState)) = 0;
}
SwapReg reg_SeekLogIfRequestMatches({"libduel_eng.SeekLogIfRequestMatches", MODULE, 0xD6658, swap_SeekLogIfRequestMatches});
void swap_CheckNativeRange7To72(SwapCtx &x) {
    const uint32_t value = x.at<uint32_t>(x.addr(kRangeWord));
    x.ret(value >= 7 && value < 73);
}
SwapReg reg_CheckNativeRange7To72({"libduel_eng.CheckNativeRange7To72", MODULE, 0xF73A4, swap_CheckNativeRange7To72});
void swap_ReadPlayerWord2C(SwapCtx &x) {
    x.ret(x.at<uint32_t>(x.addr(kPlayerWord2C)+(x.arg(0)&1u)*kPlayerRecordStride));
}
SwapReg reg_ReadPlayerWord2C({"libduel_eng.ReadPlayerWord2C", MODULE, 0xF7444, swap_ReadPlayerWord2C});
void swap_AdvanceLogCursor(SwapCtx &x) { ++x.at<uint32_t>(x.addr(kLogCursor)); }
SwapReg reg_AdvanceLogCursor({"libduel_eng.AdvanceNativeLogCursor", MODULE, 0xF74F4, swap_AdvanceLogCursor});
void swap_RewindLogCursor(SwapCtx &x) { x.at<uint32_t>(x.addr(kLogCursor)) = 0; }
SwapReg reg_RewindLogCursor({"libduel_eng.RewindNativeLogCursor", MODULE, 0xF750C, swap_RewindLogCursor});
void swap_InitializeLog(SwapCtx &x) {
    x.at<uint32_t>(x.addr(kLogMode)) = x.arg(0);
    x.at<uint32_t>(x.addr(kLogCursor)) = 0;
    x.at<uint32_t>(x.addr(kLogPointer)) = x.arg(1);
}
SwapReg reg_InitializeLog({"libduel_eng.InitializeNativeLog", MODULE, 0xF7538, swap_InitializeLog});
/* Only mode 1 writes the cursor to the guest output; reload the pointer
 * after writing because the output can alias the pointer word. */
void swap_FinalizeLog(SwapCtx &x) {
    if (x.at<uint32_t>(x.addr(kLogMode)) == 1)
        x.at<uint32_t>(x.at<uint32_t>(x.addr(kLogPointer))) = x.at<uint32_t>(x.addr(kLogCursor));
    x.ret(x.at<uint32_t>(x.addr(kLogPointer)));
}
SwapReg reg_FinalizeLog({"libduel_eng.FinalizeNativeLog", MODULE, 0xF7554, swap_FinalizeLog});
/* Index is used in full, unlike masked duel-player readers. Native copy
 * receives exactly 0x108 bytes, with no added capacity or validity check. */
void swap_CopyDeckSetupBuffer(SwapCtx &x) {
    const uint32_t record = x.addr(kDeckBufferBase)+x.arg(0)*kDeckBufferSize;
    x.ret(record);
    x.ret(duel_eng::contextCall(x, kCopyBytes, record+kDeckBufferOffset, x.arg(1), kDeckBufferSize, x.arg(3)));
}
SwapReg reg_CopyDeckSetupBuffer({"libduel_eng.CopyDeckSetupBuffer", MODULE, 0xF6AFC, swap_CopyDeckSetupBuffer});
void swap_StartDeckSetup(SwapCtx &x) {
    GuestStack frame(x, 16);
    const bool useSavedState = x.arg(0) != 0;
    const uint32_t entry = useSavedState ? kStartFromState : kStartDefault;
    const uint32_t state = useSavedState ? x.addr(kDeckStartState) : 0;
    x.ret(duel_eng::contextCall(x, entry, state, x.arg(1), x.arg(2), x.arg(3)));
}
SwapReg reg_StartDeckSetup({"libduel_eng.StartDeckSetup", MODULE, 0xF6BB4, swap_StartDeckSetup});
} // namespace
