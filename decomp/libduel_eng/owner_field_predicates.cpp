/* EU callback contracts; see docs/tf1effects/CALLBACK_QUERY_BATCH.md. */
#include "callback_query_helpers.h"

namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
void packedFieldPredicate(SwapCtx &x) {
    GuestStack frame(x, 16);
    const uint32_t packed = x.at<uint16_t>(x.arg(0)+4);
    const uint32_t serial = (packed >> 6) & 0x1FFu;
    x.ret(packed << 17);
    x.ret(contextCall(x, 0xD87B8, serial, x.arg(1), x.arg(2), x.arg(3))!=0);
}

SwapReg reg_HasOwnerGraveyardMonsters({"libduel_eng.HasOwnerGraveyardMonsters", MODULE, 0x6CCC4,
    ownerQuery<0xE98CC, OwnerArg::First, Result::Positive>});
SwapReg reg_IsContextOwner677A4Positive({"libduel_eng.IsContextOwner677A4Positive", MODULE, 0x70D40,
    ownerQuery<0x677A4, OwnerArg::Second, Result::Positive>});
SwapReg reg_IsOwnerE2038Criterion1Positive({"libduel_eng.IsOwnerE2038Criterion1Positive", MODULE, 0x71AF4,
    ownerCriterion<0xE2038, 1, Result::Positive>});
SwapReg reg_HasOwnerHandMonsters({"libduel_eng.HasOwnerHandMonsters", MODULE, 0x748C0,
    ownerQuery<0xEA3BC, OwnerArg::First, Result::Positive>});
SwapReg reg_IsContextOwner677A4AtLeastTwoAt750A0({"libduel_eng.IsContextOwner677A4AtLeastTwoAt750A0", MODULE, 0x750A0,
    ownerQuery<0x677A4, OwnerArg::Second, Result::AtLeastTwo>});
SwapReg reg_HasOwnerGraveyardId6567({"libduel_eng.HasOwnerGraveyardId6567", MODULE, 0x76568,
    ownerCriterion<0xE950C, 6567, Result::Nonzero>});
SwapReg reg_IsOwnerE1B00Criterion6682Positive({"libduel_eng.IsOwnerE1B00Criterion6682Positive", MODULE, 0x76D88,
    ownerCriterion<0xE1B00, 6682, Result::Positive>});
SwapReg reg_HasFieldCriterion5533({"libduel_eng.HasFieldCriterion5533", MODULE, 0x6E964,
    fixedFirstQuery<0xE1AB8, 5533, Result::Nonzero>});
SwapReg reg_IsActiveCount5106Zero({"libduel_eng.IsActiveCount5106Zero", MODULE, 0x71BF4,
    fixedFirstQuery<0xE0F04, 5106, Result::Zero>});
SwapReg reg_IsContextPackedFieldD87B8Nonzero({"libduel_eng.IsContextPackedFieldD87B8Nonzero", MODULE, 0x71F7C,
    packedFieldPredicate});
} // namespace
