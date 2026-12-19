/* EU callback contracts; see docs/tf1effects/CALLBACK_QUERY_BATCH.md. */
#include "callback_query_helpers.h"

namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
SwapReg reg_IsOwnerE2354Zero({"libduel_eng.IsOwnerE2354Zero", MODULE, 0xCC98,
    ownerQuery<0xE2354, OwnerArg::First, Result::Zero>});
SwapReg reg_IsOwnerE2354AtLeastThree({"libduel_eng.IsOwnerE2354AtLeastThree", MODULE, 0xFAE8,
    ownerQuery<0xE2354, OwnerArg::First, Result::AtLeastThree>});
SwapReg reg_IsContextOwner49480Positive({"libduel_eng.IsContextOwner49480Positive", MODULE, 0x15B70,
    ownerQuery<0x49480, OwnerArg::Second, Result::Positive>});
SwapReg reg_IsOwner6FF8Nonzero({"libduel_eng.IsOwner6FF8Nonzero", MODULE, 0x15C1C,
    ownerQuery<0x6FF8, OwnerArg::First, Result::Nonzero>});
SwapReg reg_IsContextOwner49480Zero({"libduel_eng.IsContextOwner49480Zero", MODULE, 0x15C8C,
    ownerQuery<0x49480, OwnerArg::Second, Result::Zero>});
SwapReg reg_IsOwner5DECPositive({"libduel_eng.IsOwner5DECPositive", MODULE, 0x15D8C,
    ownerQuery<0x5DEC, OwnerArg::First, Result::Positive>});
SwapReg reg_IsContextOwner677A4BelowTwo({"libduel_eng.IsContextOwner677A4BelowTwo", MODULE, 0x16A64,
    ownerQuery<0x677A4, OwnerArg::Second, Result::LessThanTwo>});
SwapReg reg_IsOwner5DECNegative({"libduel_eng.IsOwner5DECNegative", MODULE, 0x17638,
    ownerQuery<0x5DEC, OwnerArg::First, Result::Negative>});
SwapReg reg_HasOwnerHandLevelAtLeastFive({"libduel_eng.HasOwnerHandLevelAtLeastFive", MODULE, 0x19BC8,
    ownerCriterion<0xEA444, 5, Result::Positive>});
SwapReg reg_HasOwnerFieldProperty4823({"libduel_eng.HasOwnerFieldProperty4823", MODULE, 0x1A0A4,
    ownerCriterion<0xE2040, 4823, Result::Positive>});
} // namespace
