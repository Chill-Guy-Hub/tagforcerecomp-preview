/* EU callback contracts; see docs/tf1effects/CALLBACK_QUERY_BATCH.md. */
#include "callback_query_helpers.h"

namespace {
using namespace duel_eng;
using namespace duel_eng::callback_query;
constexpr const char *MODULE = "libduel_eng";
SwapReg reg_IsOwner5DECNotPositive({"libduel_eng.IsOwner5DECNotPositive", MODULE, 0x1A670,
    ownerQuery<0x5DEC, OwnerArg::First, Result::NotPositive>});
SwapReg reg_IsContextOwner49480ZeroAt1A698({"libduel_eng.IsContextOwner49480ZeroAt1A698", MODULE, 0x1A698,
    ownerQuery<0x49480, OwnerArg::Second, Result::Zero>});
SwapReg reg_HasOwnerTwoFaceDownSpellTraps({"libduel_eng.HasOwnerTwoFaceDownSpellTraps", MODULE, 0x1BAE0,
    ownerQuery<0xE3C50, OwnerArg::First, Result::AtLeastTwo>});
SwapReg reg_IsOwnerE2F08Nonzero({"libduel_eng.IsOwnerE2F08Nonzero", MODULE, 0x4F88C,
    ownerQuery<0xE2F08, OwnerArg::First, Result::Nonzero>});
SwapReg reg_IsOwnerE345CPositive({"libduel_eng.IsOwnerE345CPositive", MODULE, 0x67BD8,
    ownerCriterion<0xE345C, 0xFFFFFFFFu, Result::Positive>});
SwapReg reg_IsOwnerE345CNonzero({"libduel_eng.IsOwnerE345CNonzero", MODULE, 0x67C78,
    ownerCriterion<0xE345C, 0xFFFFFFFFu, Result::Nonzero>});
SwapReg reg_IsOwnerPhaseWithout13FFNonzero({"libduel_eng.IsOwnerPhaseWithout13FFNonzero", MODULE, 0x68B64,
    ownerQuery<0xD8574, OwnerArg::First, Result::Nonzero>});
SwapReg reg_IsContextOwner6779CNonzero({"libduel_eng.IsContextOwner6779CNonzero", MODULE, 0x69DA4,
    ownerQuery<0x6779C, OwnerArg::Second, Result::Nonzero>});
SwapReg reg_IsContextOwner677A4AtLeastTwo({"libduel_eng.IsContextOwner677A4AtLeastTwo", MODULE, 0x6C5AC,
    ownerQuery<0x677A4, OwnerArg::Second, Result::AtLeastTwo>});
SwapReg reg_IsOwnerE381CNonnegative({"libduel_eng.IsOwnerE381CNonnegative", MODULE, 0x6C7A0,
    ownerQuery<0xE381C, OwnerArg::First, Result::Nonnegative>});
} // namespace
