/* EU opponent-side queries. Keep the native signed count thresholds. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
template<uint32_t Fn, OwnerArg Where, Result Policy>
void opponentQuery(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t opponent = 1u - owner(x);
    x.ret(1); // The subtraction leaves 1 here, even when the opponent is 0.
    const uint32_t result = queryPlayer<Where>(x, Fn, opponent);
    x.ret(evaluate(result, Policy));
}

SwapReg reg_Opponent49480Positive({"libduel_eng.IsOpponent49480Positive", MODULE, 0x15B44,
    opponentQuery<0x49480, OwnerArg::Second, Result::Positive>});
SwapReg reg_Opponent49480AtLeastTwo({"libduel_eng.IsOpponent49480AtLeastTwo", MODULE, 0xD57C,
    opponentQuery<0x49480, OwnerArg::Second, Result::AtLeastTwo>});
SwapReg reg_OpponentTwoFieldCards({"libduel_eng.HasOpponentTwoFieldCards", MODULE, 0x15E00,
    opponentQuery<0xE366C, OwnerArg::First, Result::AtLeastTwo>});
SwapReg reg_Opponent6C04Positive({"libduel_eng.IsOpponent6C04Positive", MODULE, 0x15E30,
    opponentQuery<0x6C04, OwnerArg::First, Result::Positive>});
SwapReg reg_OpponentE2BB0AtLeastTwo({"libduel_eng.IsOpponentE2BB0AtLeastTwo", MODULE, 0x1691C,
    opponentQuery<0xE2BB0, OwnerArg::First, Result::AtLeastTwo>});
SwapReg reg_OpponentTwoGraveyardMonsters({"libduel_eng.HasOpponentTwoGraveyardMonsters", MODULE, 0x16E24,
    opponentQuery<0xE98CC, OwnerArg::First, Result::AtLeastTwo>});
SwapReg reg_Opponent6CFCNonnegative({"libduel_eng.IsOpponent6CFCNonnegative", MODULE, 0x18D5C,
    opponentQuery<0x6CFC, OwnerArg::First, Result::Nonnegative>});
SwapReg reg_OpponentE2354Positive({"libduel_eng.IsOpponentE2354Positive", MODULE, 0x1B628,
    opponentQuery<0xE2354, OwnerArg::First, Result::Positive>});
SwapReg reg_OpponentE2354Zero({"libduel_eng.IsOpponentE2354Zero", MODULE, 0x1B654,
    opponentQuery<0xE2354, OwnerArg::First, Result::Zero>});
SwapReg reg_OpponentE2354AtLeastTwo({"libduel_eng.IsOpponentE2354AtLeastTwo", MODULE, 0x1B684,
    opponentQuery<0xE2354, OwnerArg::First, Result::AtLeastTwo>});
} // namespace
