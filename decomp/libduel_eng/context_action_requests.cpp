/* EU context action requests, preserving fixed callback return conventions. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
template<uint32_t Fn, uint32_t First, uint32_t Second, uint32_t Return>
void ownerAction(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    contextCall(x, Fn, source & 1u, First, Second, x.arg(3));
    x.ret(Return);
}
template<uint32_t Mode, bool UseOwner, uint32_t Return>
void contextIdAction(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t id = x.at<uint16_t>(x.arg(0));
    const uint32_t source = UseOwner?sourceByte(x):0;
    if (UseOwner) x.ret(source);
    contextCall(x, 0xC04EC, source & 1u, id, Mode, 0);
    x.ret(Return);
}
void owner2DD64(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t source = sourceByte(x);
    x.ret(source);
    contextCall(x, 0x2DD64, source & 1u, 1, 0, 1);
    x.ret(1);
}
void opponent2DE4C(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t side = owner(x);
    x.ret(side);
    contextCall(x, 0x2DE4C, 1u-side, 1, 1, x.arg(3));
    x.ret(0);
}
void opponentBEBFC(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t opponent = 1u-owner(x);
    x.ret(1);
    contextCall(x, 0xBEBFC, opponent, 2, x.arg(2), x.arg(3));
    x.ret(0);
}
SwapReg reg_Owner2DF0C({"libduel_eng.RequestOwner2DF0CMode2", MODULE, 0x5DFF0,
    ownerAction<0x2DF0C, 0xFFFF, 2, 1>});
SwapReg reg_OwnerBEFF4({"libduel_eng.RequestOwnerBEFF4Mode3", MODULE, 0x5E01C,
    ownerAction<0xBEFF4, 3, 0, 1>});
SwapReg reg_Owner2DE4C({"libduel_eng.RequestOwner2DE4CMode1", MODULE, 0x5E1CC,
    ownerAction<0x2DE4C, 0, 1, 1>});
SwapReg reg_OwnerIdAction({"libduel_eng.RequestOwnerContextIdMode1", MODULE, 0x5FCF4,
    contextIdAction<1, true, 1>});
SwapReg reg_Owner2DD64({"libduel_eng.RequestOwner2DD64Mode1", MODULE, 0x604FC,
    owner2DD64});
SwapReg reg_Opponent2DE4C({"libduel_eng.RequestOpponent2DE4CMode1", MODULE, 0x7B33C,
    opponent2DE4C});
SwapReg reg_OpponentBEBFC({"libduel_eng.RequestOpponentBEBFCMode2", MODULE, 0x7C758,
    opponentBEBFC});
SwapReg reg_PlayerZeroIdActionA({"libduel_eng.RequestPlayerZeroContextIdMode1At7D904", MODULE, 0x7D904,
    contextIdAction<1, false, 0>});
SwapReg reg_PlayerZeroIdActionB({"libduel_eng.RequestPlayerZeroContextIdMode1At82B0C", MODULE, 0x82B0C,
    contextIdAction<1, false, 0>});
SwapReg reg_PlayerZeroIdAction17({"libduel_eng.RequestPlayerZeroContextIdMode17", MODULE, 0x878F8,
    contextIdAction<17, false, 0>});
} // namespace
