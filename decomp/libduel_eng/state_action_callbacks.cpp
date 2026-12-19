/* EU callback contracts; see docs/tf1effects/CALLBACK_QUERY_BATCH.md. */
#include "callback_query_helpers.h"

namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
constexpr uint32_t kBattleWord = 0x10C5A8;
constexpr uint32_t kDeckCount = 0x10E4FC, kPlayerWord1C = 0x10E508;
void battleWordZero(SwapCtx &x) { x.ret(x.at<uint32_t>(x.addr(kBattleWord))==0); }
void bothDecksNonempty(SwapCtx &x) {
    x.ret(x.at<uint32_t>(x.addr(kDeckCount)) && x.at<uint32_t>(x.addr(kDeckCount+kPlayerRecordStride)));
}
void combinedPlayerWordNonzero(SwapCtx &x) {
    const uint32_t first = x.at<uint32_t>(x.addr(kPlayerWord1C));
    const uint32_t second = x.at<uint32_t>(x.addr(kPlayerWord1C + kPlayerRecordStride));
    // The guest adds two words. Nonzero operands can cancel on wrap.
    x.ret(first + second != 0);
}
template<uint32_t Value> void constantResult(SwapCtx &x) { x.ret(Value); }
void requestMode10(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    contextCall(x, 0xCA9D0, x.arg(0), source & 1u, 10, x.arg(3));
    x.ret(1);
}

SwapReg reg_IsSourceOwnerNotTurnPlayerAt72130({"libduel_eng.IsSourceOwnerNotTurnPlayerAt72130", MODULE, 0x72130,
    sourceOwnerDifferent});
SwapReg reg_IsBattleWord10C5A8Zero({"libduel_eng.IsBattleWord10C5A8Zero", MODULE, 0x75970,
    battleWordZero});
SwapReg reg_AreBothDecksNonempty({"libduel_eng.AreBothDecksNonempty", MODULE, 0x75ED8,
    bothDecksNonempty});
SwapReg reg_IsCombinedPlayerWord1CNonzero({"libduel_eng.IsCombinedPlayerWord1CNonzero", MODULE, 0x76C34,
    combinedPlayerWordNonzero});
SwapReg reg_ReturnZeroAt7E5F0({"libduel_eng.ReturnZeroAt7E5F0", MODULE, 0x7E5F0,
    constantResult<0>});
SwapReg reg_RequestSourceOwnerMode10ThenOne({"libduel_eng.RequestSourceOwnerMode10ThenOne", MODULE, 0x608C8,
    requestMode10});
SwapReg reg_QueueSourceOwnerDeckShuffleThenZero({"libduel_eng.QueueSourceOwnerDeckShuffleThenZero", MODULE, 0x7B36C,
    ownerQuery<0xC05F8, OwnerArg::First, Result::AlwaysZero>});
SwapReg reg_Call78168ThenZero({"libduel_eng.Call78168ThenZero", MODULE, 0x7CAE8,
    plainQuery<0x78168, Result::AlwaysZero>});
SwapReg reg_Call78240ThenZero({"libduel_eng.Call78240ThenZero", MODULE, 0x7E5D0,
    plainQuery<0x78240, Result::AlwaysZero>});
SwapReg reg_CallC066CThenZero({"libduel_eng.CallC066CThenZero", MODULE, 0x8D684,
    plainQuery<0xC066C, Result::AlwaysZero>});
} // namespace
