/* EU player-record predicates; do not infer unknown field semantics. */
#include "callback_query_helpers.h"
namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void ownerFlag25(SwapCtx &x) { x.ret((ownerWord(x, offsetof(DuelPlayerStateFlags, flags))>>25)&1u); }
template<uint32_t Id>
void fieldIdEquals(SwapCtx &x) {
    const uint32_t firstSlot = x.addr(offsetOf(kFieldCardSlots)) + owner(x) * kPlayerRecordStride;
    const uint32_t fieldSpell = firstSlot + kFieldSpellZone * kFieldCardSlotStride;
    const uint32_t cardId = x.at<uint16_t>(fieldSpell) & 0x1FFFu;
    x.ret(cardId == Id);
}
void ownerHandBelowSeven(SwapCtx &x) { x.ret(ownerWord(x, kRecordHandCount)<7); }
void selectedDeckNonzero(SwapCtx &x) {
    const uint32_t player = selectedPlayer(x, owner(x));
    x.ret(playerRecordWord(x, player, kRecordDeckCount) != 0);
}
void ownerExtraDeckNonempty(SwapCtx &x) { x.ret(ownerWord(x, kRecordExtraDeckCount)!=0); }
void opponentHandNonzero(SwapCtx &x) { x.ret(opponentWord(x, kRecordHandCount)!=0); }
void ownerDeckAtLeastThree(SwapCtx &x) { x.ret(ownerWord(x, kRecordDeckCount)>=3); }
void opponentDeckNonzero(SwapCtx &x) { x.ret(opponentWord(x, kRecordDeckCount)!=0); }
void opponentHandAtLeastFour(SwapCtx &x) { x.ret(opponentWord(x, kRecordHandCount)>=4); }
SwapReg reg_OwnerFlag25({"libduel_eng.IsOwnerPlayerFlag25Set", MODULE, 0x16E54,
    ownerFlag25});
SwapReg reg_FieldIdZero({"libduel_eng.IsOwnerFieldOffsetF8IdZero", MODULE, 0x17230,
    fieldIdEquals<0>});
SwapReg reg_OwnerHandBelowSeven({"libduel_eng.IsOwnerHandBelowSeven", MODULE, 0x199E8,
    ownerHandBelowSeven});
SwapReg reg_FieldId175E({"libduel_eng.IsOwnerFieldOffsetF8Id175E", MODULE, 0x1B7F4,
    fieldIdEquals<0x175E>});
SwapReg reg_SelectedDeckNonzero({"libduel_eng.IsSelectedSideDeckNonempty", MODULE, 0x67C00,
    selectedDeckNonzero});
SwapReg reg_OwnerWord18Nonzero({"libduel_eng.IsOwnerRecordWord18Nonzero", MODULE, 0x67F04,
    ownerExtraDeckNonempty});
SwapReg reg_OpponentHandNonzero({"libduel_eng.IsOpponentHandNonempty", MODULE, 0x68B88,
    opponentHandNonzero});
SwapReg reg_OwnerDeckAtLeastThree({"libduel_eng.HasOwnerThreeDeckCards", MODULE, 0x6C578,
    ownerDeckAtLeastThree});
SwapReg reg_OpponentDeckNonzero({"libduel_eng.IsOpponentDeckNonempty", MODULE, 0x6DFB8,
    opponentDeckNonzero});
SwapReg reg_OpponentHandAtLeastFour({"libduel_eng.HasOpponentFourHandCards", MODULE, 0x6E290,
    opponentHandAtLeastFour});
} // namespace
