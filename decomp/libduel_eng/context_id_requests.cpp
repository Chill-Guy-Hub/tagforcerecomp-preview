/* EU context callbacks; preserve native call and return contracts. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
enum class Side { Owner, Opposite, Zero, Turn, OppositeMasked };
enum class Payload { Zero, Serial, Halfword12 };
/* Serial extraction and owner selection are separate native contracts. */
template<Side S, uint32_t Mode, Payload P, uint32_t Return, uint32_t FixedId = 0>
void requestId(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t context = x.arg(0), source = sourceByte(x);
    const uint32_t id = FixedId?FixedId:x.at<uint16_t>(context);
    const uint32_t cardOwner = source & 1u;
    uint32_t side = 0;
    if constexpr (S == Side::Owner) {
        side = cardOwner;
        x.ret(source);
    } else if constexpr (S == Side::Opposite || S == Side::OppositeMasked) {
        side = 1u - cardOwner;
        x.ret(S == Side::Opposite ? 1u : cardOwner);
    } else if constexpr (S == Side::Turn) {
        const uint32_t address = x.addr(offsetOf(kDuelTurnPlayer));
        side = x.at<uint32_t>(address);
        x.ret((address + 0x8000u) & 0xFFFF0000u);
    }

    uint32_t payload = 0;
    if constexpr (P == Payload::Serial) {
        const uint32_t packed = x.at<uint16_t>(context + 4);
        payload = serialFromFlags(packed);
        x.ret(packed << 17);
    } else if constexpr (P == Payload::Halfword12) {
        payload = x.at<uint16_t>(context + 12);
    }
    contextCall(x, 0xC04EC, side, id, Mode, payload);
    x.ret(Return);
}
SwapReg reg_RequestOwnerIdMode1Serial({"libduel_eng.RequestOwnerIdMode1Serial", MODULE, 0x5F9CC,
    requestId<Side::Owner, 1, Payload::Serial, 1>});
SwapReg reg_RequestOwner16BEMode1Serial({"libduel_eng.RequestOwner16BEMode1Serial", MODULE, 0x600A0,
    requestId<Side::Owner, 1, Payload::Serial, 1, 0x16BE>});
SwapReg reg_RequestOwnerIdMode4({"libduel_eng.RequestOwnerIdMode4", MODULE, 0x8B8A8,
    requestId<Side::Owner, 4, Payload::Zero, 0>});
SwapReg reg_RequestPlayerZeroIdMode17At8F6A8({"libduel_eng.RequestPlayerZeroIdMode17At8F6A8", MODULE, 0x8F6A8,
    requestId<Side::Zero, 17, Payload::Zero, 0>});
SwapReg reg_RequestOwnerIdMode5({"libduel_eng.RequestOwnerIdMode5", MODULE, 0x91010,
    requestId<Side::Owner, 5, Payload::Zero, 0>});
SwapReg reg_RequestOpponentIdMode17({"libduel_eng.RequestOpponentIdMode17", MODULE, 0x915C0,
    requestId<Side::Opposite, 17, Payload::Zero, 0>});
SwapReg reg_RequestOwnerIdMode4Serial({"libduel_eng.RequestOwnerIdMode4Serial", MODULE, 0x92084,
    requestId<Side::Owner, 4, Payload::Serial, 0>});
SwapReg reg_RequestOpponentIdMode1Payload12({"libduel_eng.RequestOpponentIdMode1Payload12", MODULE, 0x94B80,
    requestId<Side::OppositeMasked, 1, Payload::Halfword12, 0>});
SwapReg reg_RequestOpponentIdMode5({"libduel_eng.RequestOpponentIdMode5", MODULE, 0x95860,
    requestId<Side::Opposite, 5, Payload::Zero, 0>});
SwapReg reg_RequestTurnPlayerIdMode1({"libduel_eng.RequestTurnPlayerIdMode1", MODULE, 0x8D010,
    requestId<Side::Turn, 1, Payload::Zero, 0>});
} // namespace
