/* EU callback contracts; see docs/tf1effects/CALLBACK_QUERY_BATCH.md. */
#include "callback_query_helpers.h"

namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void forwardOwner395C(SwapCtx &x) {
    const uint32_t source = sourceByte(x);
    x.ret(source);
    x.ret(contextCall(x, 0x395C, source & 1u, x.arg(1), x.arg(2), x.arg(3)));
}

SwapReg reg_Map678B8ToSignedChoice({"libduel_eng.Map678B8ToSignedChoice", MODULE, 0x5EC7C,
    plainQuery<0x678B8, Result::SignedChoice>});
SwapReg reg_Map67910ToSignedChoice({"libduel_eng.Map67910ToSignedChoice", MODULE, 0x5F9A4,
    plainQuery<0x67910, Result::SignedChoice>});
SwapReg reg_Map6D6BCToZeroOrTwo({"libduel_eng.Map6D6BCToZeroOrTwo", MODULE, 0x6D694,
    plainQuery<0x6D6BC, Result::TwiceBoolean>});
SwapReg reg_Map67844ToZeroOrTwo({"libduel_eng.Map67844ToZeroOrTwo", MODULE, 0x6FA2C,
    plainQuery<0x67844, Result::TwiceBoolean>});
SwapReg reg_IsCallback504A0Positive({"libduel_eng.IsCallback504A0Positive", MODULE, 0x71FA4,
    callbackQuery<0x504A0, Result::Positive>});
SwapReg reg_IsCallback531F4Positive({"libduel_eng.IsCallback531F4Positive", MODULE, 0x721DC,
    callbackQuery<0x531F4, Result::Positive>});
SwapReg reg_IsCallback51340Positive({"libduel_eng.IsCallback51340Positive", MODULE, 0x75128,
    callbackQuery<0x51340, Result::Positive>});
SwapReg reg_IsCallback50A34AtLeastTwo({"libduel_eng.IsCallback50A34AtLeastTwo", MODULE, 0x75848,
    callbackQuery<0x50A34, Result::AtLeastTwo>});
SwapReg reg_QueueOwnerC46BC31ThenZero({"libduel_eng.QueueOwnerC46BC31ThenZero", MODULE, 0x9DE04,
    ownerCriterion<0xC46BC, 31, Result::AlwaysZero>});
SwapReg reg_ForwardOwnerTo395C({"libduel_eng.ForwardOwnerTo395C", MODULE, 0x15CB4,
    forwardOwner395C});
} // namespace
