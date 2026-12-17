/* EU pending-notification eligibility. Codes remain numeric native contracts.
 */
#include "callback_frame.h"
#include "native_call.h"
#include <algorithm>
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t CardPredicate150 = 0xFC150;
constexpr uint32_t CardPredicate210 = 0xFC210;
} // namespace fn
constexpr uint32_t kPendingCount = 0x10CFB0, kPendingCodes = 0x10CFB8;
constexpr uint32_t kSelectedModes = 0x10C088, kTurn = 0x111C60;
constexpr uint32_t kDispatchTable = 0x10A0F8;
enum class Rule {
  Skip,
  SelectedMode,
  Ids02,
  Ids03,
  Ids04,
  SelectedOrOtherTurn,
  Predicate06,
  Predicate07,
  Predicate08,
  Ids09,
  Ids0B,
  Ids10,
  Always,
  OtherTurn4851,
  Ids18,
  Ids19,
  Ids1B,
  Ids1D
};
// Human-readable eligibility contracts for the immutable EU 34-entry table.
constexpr std::array<Rule, 34> kRules{
    Rule::Skip,        Rule::SelectedMode, Rule::Ids02,
    Rule::Ids03,       Rule::Ids04,        Rule::SelectedOrOtherTurn,
    Rule::Predicate06, Rule::Predicate07,  Rule::Predicate08,
    Rule::Ids09,       Rule::Skip,         Rule::Ids0B,
    Rule::Skip,        Rule::Always,       Rule::Always,
    Rule::Always,      Rule::Ids10,        Rule::Skip,
    Rule::Always,      Rule::Always,       Rule::Always,
    Rule::Always,      Rule::Always,       Rule::OtherTurn4851,
    Rule::Ids18,       Rule::Ids19,        Rule::Skip,
    Rule::Ids1B,       Rule::Skip,         Rule::Ids1D,
    Rule::Skip,        Rule::Always,       Rule::Always,
    Rule::Always};
struct IdSet {
  const uint16_t *values;
  size_t size;
};
constexpr uint16_t kIds02[]{5549, 5616, 4894};
constexpr uint16_t kIds03[]{6278, 6140, 5234, 4952};
constexpr uint16_t kIds04[]{5234};
constexpr uint16_t kIds06[]{5856, 5624, 5619, 5574, 5490, 5400,
                            5114, 4836, 4813, 4688, 4687};
constexpr uint16_t kIds07[]{5856, 5624, 5574, 5490, 5400,
                            5114, 4836, 4813, 4688, 4687};
constexpr uint16_t kIds08[]{6817, 6542, 6493, 6446, 6364, 6360,
                            5856, 5624, 5400, 5135, 5114, 4813};
constexpr uint16_t kIds09[]{6446, 5135};
constexpr uint16_t kIds0B[]{4823};
constexpr uint16_t kIds10[]{4954, 4946};
constexpr uint16_t kIds18[]{4942};
constexpr uint16_t kIds19[]{5404, 4947};
constexpr uint16_t kIds1B[]{6825, 6763, 6678, 6494, 5557,
                            4939, 4955, 4941, 4940};
constexpr uint16_t kIds1D[]{4948};
/** Adapt a literal ID set without owning/copying guest or catalog data. */
template <size_t N> constexpr IdSet ids(const uint16_t (&values)[N]) {
  return {values, N};
}
/** Test the full card argument. Successful native ID branches return1; a miss
 * leaves the last comparison literal in r2, visible at predicate boundaries. */
bool matchesIds(SwapCtx &x, IdSet set) {
  const auto found = std::find(set.values, set.values + set.size, x.c->r[17]);
  x.c->r[2] = found != set.values + set.size ? 1u : set.values[set.size - 1];
  return found != set.values + set.size;
}
/** Numeric code6/7/8 predicates, after each code's independent literal bypass
 * set. Code6 requires predicate150 nonzero and predicate210 zero. Codes7/8
 * require only150 nonzero. Preserve the first call's full result and residual
 * registers at the second boundary, and never cache pending globals there. */
bool matchesPredicate(SwapCtx &x, Rule rule) {
  const auto set = rule == Rule::Predicate06   ? ids(kIds06)
                   : rule == Rule::Predicate07 ? ids(kIds07)
                                               : ids(kIds08);
  if (matchesIds(x, set))
    return true;
  x.c->r[4] = x.c->r[17];
  const auto returnOffset = rule == Rule::Predicate06   ? offsetOf(0x09F15A7C)
                            : rule == Rule::Predicate07 ? offsetOf(0x09F15B34)
                                                        : offsetOf(0x09F15BF4);
  ctx::callAt(x, fn::CardPredicate150, returnOffset);
  if (!x.c->r[2])
    return false;
  if (rule != Rule::Predicate06)
    return true;
  x.c->r[4] = x.c->r[17];
  ctx::callAt(x, fn::CardPredicate210, offsetOf(0x09F15A8C));
  return x.c->r[2] == 0;
}
/** Evaluate one pending code's verified rule. Selected-mode addressing uses the
 * full player argument, not owner masking. The turn comparisons are full-word
 * equalities. These are native routing conditions, not inferred event owners.
 */
bool matchesRule(SwapCtx &x, Rule rule) {
  switch (rule) {
  case Rule::Skip:
    return false;
  case Rule::Always:
    return true;
  case Rule::SelectedMode:
    x.c->r[3] = x.c->r[18] << 2;
    x.c->r[2] = x.at<uint32_t>(x.addr(kSelectedModes) + x.c->r[3]);
    return x.c->r[2] == 1;
  case Rule::SelectedOrOtherTurn:
    x.c->r[3] = x.at<uint32_t>(x.addr(kSelectedModes) + (x.c->r[18] << 2));
    if (x.c->r[3] == 1)
      return true;
    x.c->r[3] = 6824;
    return x.c->r[17] == 6824 || x.c->r[18] != ctx::word(x, kTurn);
  case Rule::OtherTurn4851:
    return x.c->r[18] != ctx::word(x, kTurn) && x.c->r[17] == 4851;
  case Rule::Predicate06:
  case Rule::Predicate07:
  case Rule::Predicate08:
    return matchesPredicate(x, rule);
  case Rule::Ids02:
    return matchesIds(x, ids(kIds02));
  case Rule::Ids03:
    return matchesIds(x, ids(kIds03));
  case Rule::Ids04:
    return matchesIds(x, ids(kIds04));
  case Rule::Ids09:
    return matchesIds(x, ids(kIds09));
  case Rule::Ids0B:
    return matchesIds(x, ids(kIds0B));
  case Rule::Ids10:
    return matchesIds(x, ids(kIds10));
  case Rule::Ids18:
    return matchesIds(x, ids(kIds18));
  case Rule::Ids19:
    return matchesIds(x, ids(kIds19));
  case Rule::Ids1B:
    return matchesIds(x, ids(kIds1B));
  case Rule::Ids1D:
    return matchesIds(x, ids(kIds1D));
  }
  return false;
}
/** Return whether any currently pending notification qualifies for player/card.
 * Reload the full count for each index; skip codes>=34 and explicit skip rules.
 * Codes1/5 return their Boolean immediately, including terminal false. Other
 * nonqualifying rules continue; skip codes do not reject the whole sequence.
 * Do not consult pending payload words.
 * Predicate calls may change count, subsequent codes, modes, turn and scratch
 * registers. Saved player/card stay fixed for this invocation. The immutable
 * original EU dispatch contracts are represented by typed rules; original
 * internal table labels remain generated and are not registered as aliases.
 * The only direct stores are the original16-byte s0/s1/s2/ra save frame. */
void hasEligiblePendingNotification(SwapCtx &x) {
  CallbackFrame<3> frame(x);
  x.c->r[18] = x.arg(0);
  x.c->r[17] = x.arg(1);
  x.c->r[16] = 0;
  while (true) {
    x.c->r[2] = x.c->r[16] < ctx::word(x, kPendingCount);
    if (!x.c->r[2]) {
      x.ret(0);
      return;
    }
    const auto code = x.at<uint8_t>(x.addr(kPendingCodes) + x.c->r[16]);
    x.c->r[1] = code < kRules.size();
    if (x.c->r[1]) {
      x.c->r[3] = x.addr(kDispatchTable);
      const auto rule = kRules[code];
      const bool qualified = matchesRule(x, rule);
      // These two table destinations return their Boolean immediately, even
      // when zero. Other failed rules continue to the next pending event.
      if (qualified || rule == Rule::SelectedMode ||
          rule == Rule::SelectedOrOtherTurn) {
        x.ret(qualified);
        return;
      }
    }
    ++x.c->r[16];
  }
}
SwapReg reg({"libduel_eng.HasEligiblePendingNotification", "libduel_eng",
             offsetOf(0x09F158C0), hasEligiblePendingNotification});
} // namespace
