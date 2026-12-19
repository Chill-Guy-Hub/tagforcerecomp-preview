/* EU callback contracts; see docs/tf1effects/CALLBACK_QUERY_BATCH.md. */
#include "callback_query_helpers.h"

namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void sourceOwnerEqual(SwapCtx &x) { x.ret(sourceOwnerMatchesTurn(x)); }
uint32_t phase(SwapCtx &x) { return x.at<uint32_t>(x.addr(offsetOf(kDuelPhase))); }
void phaseAtLeastTwo(SwapCtx &x) { x.ret(phase(x)>=2); }
void phaseNotThree(SwapCtx &x) { x.ret(phase(x)!=3); }
void phaseTwo(SwapCtx &x) { x.ret(phase(x)==2); }
void phaseBelowFour(SwapCtx &x) { x.ret(phase(x)<4); }
void event24(SwapCtx &x) {
    const uint16_t header = x.at<uint16_t>(x.arg(0) + 2);
    const uint32_t event = (header >> 6) & 0x3Fu;
    x.ret(event == 24);
}
template<uint32_t Value> void constantResult(SwapCtx &x) { x.ret(Value); }

SwapReg reg_IsSourceOwnerNotTurnPlayer({"libduel_eng.IsSourceOwnerNotTurnPlayer", MODULE, 0xB714,
    sourceOwnerDifferent});
SwapReg reg_IsDuelPhaseAtLeastTwo({"libduel_eng.IsDuelPhaseAtLeastTwo", MODULE, 0xC4A8,
    phaseAtLeastTwo});
SwapReg reg_IsSourceOwnerTurnPlayer({"libduel_eng.IsSourceOwnerTurnPlayer", MODULE, 0xCE5C,
    sourceOwnerEqual});
SwapReg reg_ReturnTrueAt15B3C({"libduel_eng.ReturnTrueAt15B3C", MODULE, 0x15B3C,
    constantResult<1>});
SwapReg reg_ReturnZeroAt48D64({"libduel_eng.ReturnZeroAt48D64", MODULE, 0x48D64,
    constantResult<0>});
SwapReg reg_ReturnTwoAt48D6C({"libduel_eng.ReturnTwoAt48D6C", MODULE, 0x48D6C,
    constantResult<2>});
SwapReg reg_IsDuelPhaseNotThree({"libduel_eng.IsDuelPhaseNotThree", MODULE, 0x67FDC,
    phaseNotThree});
SwapReg reg_IsContextEvent24({"libduel_eng.IsContextEvent24", MODULE, 0x6A78C,
    event24});
SwapReg reg_IsDuelPhaseTwo({"libduel_eng.IsDuelPhaseTwo", MODULE, 0x6B61C,
    phaseTwo});
SwapReg reg_IsDuelPhaseBelowFour({"libduel_eng.IsDuelPhaseBelowFour", MODULE, 0x6D410,
    phaseBelowFour});
} // namespace
