/* EU graveyard and deck coordinate visitors built on the live zone traversal. */
#include "zone_traversal.h"

namespace {
using namespace duel_eng;
using zone_traversal::Side;
using zone_traversal::Visit;

constexpr uint32_t kGraveyardCoordinate = 14, kDeckCoordinate = 13;
constexpr int32_t kNoLimit = 0;

/** Graveyard entries of the argument owner, coordinate 14. Two EU copies. */
void visitOwnGraveyardA(SwapCtx &x) {
  zone_traversal::visitLive(x, Visit{kGraveyardStorage, kGraveyardCoordinate, 0x09F1FBE0, Side::Own, kNoLimit});
}
void visitOwnGraveyardB(SwapCtx &x) {
  zone_traversal::visitLive(x, Visit{kGraveyardStorage, kGraveyardCoordinate, 0x09F207E4, Side::Own, kNoLimit});
}
/** Graveyard entries of the opposite owner (`1 - owner`, passed unmasked). */
void visitOppositeGraveyard(SwapCtx &x) {
  zone_traversal::visitLive(x, Visit{kGraveyardStorage, kGraveyardCoordinate, 0x09F1BBB4, Side::Opposite, kNoLimit});
}
/** Up to the first five deck entries of the argument owner, coordinate 13. */
void visitOwnDeckTopFive(SwapCtx &x) {
  zone_traversal::visitLive(x, Visit{kDeckStorage, kDeckCoordinate, 0x09F186C4, Side::Own, 5});
}
/** Up to the first five deck entries of the opposite owner. */
void visitOppositeDeckTopFive(SwapCtx &x) {
  zone_traversal::visitLive(x, Visit{kDeckStorage, kDeckCoordinate, 0x09F1957C, Side::Opposite, 5});
}
/** Up to the first three deck entries of the argument owner. */
void visitOwnDeckTopThree(SwapCtx &x) {
  zone_traversal::visitLive(x, Visit{kDeckStorage, kDeckCoordinate, 0x09F1D4D0, Side::Own, 3});
}

// clang-format off
SwapReg rGraveA({"libduel_eng.VisitOwnGraveyardCoordinatesA","libduel_eng",offsetOf(0x09F1FB98),visitOwnGraveyardA});
SwapReg rGraveB({"libduel_eng.VisitOwnGraveyardCoordinatesB","libduel_eng",offsetOf(0x09F2079C),visitOwnGraveyardB});
SwapReg rGraveOpp({"libduel_eng.VisitOppositeGraveyardCoordinates","libduel_eng",offsetOf(0x09F1BB68),visitOppositeGraveyard});
SwapReg rDeck5({"libduel_eng.VisitOwnDeckTopFiveCoordinates","libduel_eng",offsetOf(0x09F1867C),visitOwnDeckTopFive});
SwapReg rDeck5Opp({"libduel_eng.VisitOppositeDeckTopFiveCoordinates","libduel_eng",offsetOf(0x09F19530),visitOppositeDeckTopFive});
SwapReg rDeck3({"libduel_eng.VisitOwnDeckTopThreeCoordinates","libduel_eng",offsetOf(0x09F1D488),visitOwnDeckTopThree});
// clang-format on
} // namespace
