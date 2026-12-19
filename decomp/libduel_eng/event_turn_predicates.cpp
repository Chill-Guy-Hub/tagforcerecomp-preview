/* EU context callbacks; preserve native call and return contracts. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";

uint32_t payloadOwner(SwapCtx &x) {
    return (x.at<uint8_t>(x.arg(0) + 21) >> 1) & 1u;
}

void eventSixOrSeven(SwapCtx &x) {
    const uint32_t event = sourceEventCode(x);
    x.ret(event == 6 || event == 7);
}

void event29PayloadOwner(SwapCtx &x) {
    x.ret(sourceEventCode(x) == 29 && payloadOwner(x) == owner(x));
}

void event22DifferentPayloadOwner(SwapCtx &x) {
    const bool different = sourceEventCode(x) == 22 && payloadOwner(x) != owner(x);
    x.ret(different ? 2 : 0);
}

uint32_t currentPhase(SwapCtx &x) {
    return x.at<uint32_t>(x.addr(offsetOf(kDuelPhase)));
}

// Only the phase-2 and before-phase-4 opponent entries require an exact
// opponent. The other two accept any turn word different from the owner.
bool isOpponentsTurn(SwapCtx &x) {
    return x.at<uint32_t>(x.addr(offsetOf(kDuelTurnPlayer))) == 1u - owner(x);
}

void nonOwnerStandby(SwapCtx &x) { x.ret(!sourceOwnerMatchesTurn(x) && currentPhase(x) == 1); }
void ownerBeforeMainTwo(SwapCtx &x) { x.ret(sourceOwnerMatchesTurn(x) && currentPhase(x) < 4); }
void opponentMainOne(SwapCtx &x) { x.ret(isOpponentsTurn(x) && currentPhase(x) == 2); }
void opponentBeforeMainTwo(SwapCtx &x) { x.ret(isOpponentsTurn(x) && currentPhase(x) < 4); }
void nonOwnerBattle(SwapCtx &x) { x.ret(!sourceOwnerMatchesTurn(x) && currentPhase(x) == 3); }

void compareContextOwners(SwapCtx &x) {
    const uint32_t other = x.arg(1);
    x.ret(other && (x.at<uint8_t>(other+2)&1u)!=owner(x));
}
SwapReg reg_IsEventSixOrSeven({"libduel_eng.IsEventSixOrSeven", MODULE, 0x68E6C,
    eventSixOrSeven});
SwapReg reg_IsEvent29PayloadOwner({"libduel_eng.IsEvent29PayloadOwner", MODULE, 0x6A980,
    event29PayloadOwner});
SwapReg reg_MapEvent22DifferentPayloadOwnerToTwo({"libduel_eng.MapEvent22DifferentPayloadOwnerToTwo", MODULE, 0x70904,
    event22DifferentPayloadOwner});
SwapReg reg_IsOpponentTurnPhaseOne({"libduel_eng.IsOpponentTurnPhaseOne", MODULE, 0x6F5FC,
    nonOwnerStandby});
SwapReg reg_IsOwnerTurnPhaseBelowFour({"libduel_eng.IsOwnerTurnPhaseBelowFour", MODULE, 0x6F630,
    ownerBeforeMainTwo});
SwapReg reg_IsOpponentTurnPhaseTwo({"libduel_eng.IsOpponentTurnPhaseTwo", MODULE, 0x72B40,
    opponentMainOne});
SwapReg reg_IsOpponentTurnPhaseBelowFour({"libduel_eng.IsOpponentTurnPhaseBelowFour", MODULE, 0x73E10,
    opponentBeforeMainTwo});
SwapReg reg_IsOpponentTurnPhaseThree({"libduel_eng.IsOpponentTurnPhaseThree", MODULE, 0x774DC,
    nonOwnerBattle});
SwapReg reg_HaveDifferentContextOwnersAtF754({"libduel_eng.HaveDifferentContextOwnersAtF754", MODULE, 0xF754,
    compareContextOwners});
SwapReg reg_HaveDifferentContextOwnersAtF804({"libduel_eng.HaveDifferentContextOwnersAtF804", MODULE, 0xF804,
    compareContextOwners});
} // namespace
