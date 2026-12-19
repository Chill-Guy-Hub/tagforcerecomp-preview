/* EU operand persistence and coordinate queries. Native callers own capacity. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
constexpr const char *MODULE = "libduel_eng";
namespace fn {
constexpr uint32_t SummonConstructor = 0x219D8;
constexpr uint32_t AppendScalar = 0xA2D00, AppendPacked = 0xA2E18, PersistField = 0xA2EAC;
constexpr uint32_t EmitSelection = 0xC45C8, ReadCoordinate = 0xA30AC, ContainsCoordinate = 0xA3458;
constexpr uint32_t CandidatePredicate = 0x48F1C, ExternalSelection = 0x13188, LocalSelection = 0xA4240;
}
constexpr uint32_t kOverflowTokenWord = 0x10CE74, kOverflowPool = 0x10CE78;
constexpr uint32_t kBattleSide = 0x10C5A0, kBattleSlot = 0x10C5BC, kSelectionMode = 0x10C088;
constexpr uint32_t kInlineCapacity = 5, kOperandCount = 6, kScalarCount = 7;
constexpr uint32_t kOperandStart = 8, kOverflowTokenOffset = 18, kRingSize = 128;
constexpr uint32_t kSourceByte = 2, kSourceFlagsByte = 3;

uint32_t relocatedHighHalf(SwapCtx &x, uint32_t offset) {
    return (x.addr(offset) + 0x8000u) & 0xFFFF0000u;
}
/* Select policy 2, forwarding the previous a3 in a4. */
void swap_EnterPolicy2SummonConstructor(SwapCtx &x) {
    x.ret(x.callLocal(fn::SummonConstructor, x.arg(0), x.arg(1), x.arg(2),
        2, x.arg(3), x.arg(5), x.arg(6), x.arg(7)));
}
SwapReg reg_EnterPolicy2SummonConstructor({"libduel_eng.EnterPolicy2SummonConstructor", MODULE,
    0x21BE4, swap_EnterPolicy2SummonConstructor});

/* Increment byte+7 first, then write halfword at old-index slot; preserve r2. */
void swap_AppendScalarOperand(SwapCtx &x) {
    const uint32_t context = x.arg(0);
    auto &count = x.at<uint8_t>(context + kScalarCount);
    const uint32_t index = count++;
    x.at<uint16_t>(context + kOperandStart + 2 * index) = uint16_t(x.arg(1));
    x.c->r[6] = index;
}
SwapReg reg_AppendScalarOperand({"libduel_eng.AppendScalarOperand", MODULE,
    fn::AppendScalar, swap_AppendScalarOperand});

/* Owner and opposite-owner callbacks return 1 regardless of native result. */
template<bool Opposite> void appendSide(SwapCtx &x) {
    const uint32_t context = x.arg(0), source = x.at<uint8_t>(context + kSourceByte);
    const uint32_t owner = source & 1u;
    GuestStack frame(x, 16);
    x.ret(Opposite ? 1u - owner : source);
    contextCall(x, fn::AppendScalar, context, Opposite ? 1u - owner : owner, x.arg(2), x.arg(3));
    x.ret(1);
}
SwapReg reg_AppendOwnerOperand({"libduel_eng.AppendOwnerOperand", MODULE, 0xA4934, appendSide<false>});
SwapReg reg_AppendOppositeOperand({"libduel_eng.AppendOppositeOwnerOperand", MODULE, 0xA4958, appendSide<true>});

void swap_SelectSakuretsuBattleOperand(SwapCtx &x) {
    GuestStack frame(x, 16);
    x.ret(relocatedHighHalf(x, kBattleSlot));
    contextCall(x, fn::PersistField, x.arg(0), x.at<uint32_t>(x.addr(kBattleSide)),
        x.at<uint32_t>(x.addr(kBattleSlot)), x.arg(3));
    x.ret(1);
}
SwapReg reg_SelectSakuretsuBattleOperand({"libduel_eng.SelectSakuretsuBattleOperand", MODULE,
    0xA4988, swap_SelectSakuretsuBattleOperand});

/* Predicate must accept first; only then test for an already stored coordinate. */
void swap_CheckUnselectedCandidate(SwapCtx &x) {
    const uint32_t context = x.arg(0), side = x.arg(1), zone = x.arg(2);
    GuestStack frame(x, 16);
    if (!contextCall(x, fn::CandidatePredicate, context, side, zone, x.arg(3))) {
        x.ret(0);
        return;
    }
    x.ret(contextCall(x, fn::ContainsCoordinate, context, side, zone, x.arg(3)) == 0);
}
SwapReg reg_CheckUnselectedCandidate({"libduel_eng.CheckUnselectedCandidate", MODULE,
    0xA49B4, swap_CheckUnselectedCandidate});

/* At five operands store the overflow token, above five leave inline data alone.
 * Selection packet ordinal uses the live count; increment after the request. */
void swap_AppendSelectedOperandAndRequest(SwapCtx &x) {
    const uint32_t context = x.arg(0), side = x.arg(1), zone = x.arg(2), key = x.arg(3);
    GuestStack frame(x, 32);
    auto &count = x.at<uint8_t>(context + kOperandCount);
    if (count < kInlineCapacity) {
        contextCall(x, fn::AppendPacked, context, side, zone, key);
    } else if (count == kInlineCapacity) {
        // Snapshot the ring position once, on the first overflow only.
        const uint32_t token = x.at<uint32_t>(x.addr(kOverflowTokenWord));
        x.ret(token);
        x.at<uint16_t>(context + kOverflowTokenOffset) = static_cast<uint16_t>(token);
    } else {
        x.ret(kInlineCapacity); // Scratch result at the selection call.
    }

    // Both calls can change the count. Use its current value at each step.
    contextCall(x, fn::EmitSelection, side, zone, key, count);
    ++count;
}
SwapReg reg_AppendSelectedOperandAndRequest({"libduel_eng.AppendSelectedOperandAndRequest", MODULE,
    0xA300C, swap_AppendSelectedOperandAndRequest});

/* Native coroutine routing uses owner XOR source bit6 and exact mode 1. */
void swap_SelectFieldTargetCoroutine(SwapCtx &x) {
    const uint32_t context = x.arg(0), owner = x.at<uint8_t>(context + kSourceByte) & 1u;
    const uint32_t side = owner ^ ((x.at<uint8_t>(context + kSourceFlagsByte) >> 6) & 1u);
    GuestStack frame(x, 16);
    x.ret(1);
    if (x.at<uint32_t>(x.addr(kSelectionMode) + 4 * side) == 1) {
        x.ret(contextCall(x, fn::ExternalSelection, context, x.arg(1),
            x.at<uint16_t>(context), x.arg(3)));
    } else {
        x.ret(contextCall(x, fn::LocalSelection, context, x.arg(1), owner, x.arg(3)));
    }
}
SwapReg reg_SelectFieldTargetCoroutine({"libduel_eng.SelectFieldTargetCoroutine", MODULE,
    0xA4330, swap_SelectFieldTargetCoroutine});

/* Native signed index comparison and remainder, also used by the identity
 * reader. Express wrap with unsigned arithmetic; preserve negative residues. */
uint32_t coordinateAddress(SwapCtx &x, uint32_t context, uint32_t index) {
    if (static_cast<int32_t>(index) < static_cast<int32_t>(kInlineCapacity))
        return context + kOperandStart + 2u * index;

    const uint32_t token = x.at<uint16_t>(context + kOverflowTokenOffset);
    const uint32_t position = token + index - kInlineCapacity;
    const int32_t remainder = static_cast<int32_t>(position) % static_cast<int32_t>(kRingSize);
    return x.addr(kOverflowPool) + 2u * static_cast<uint32_t>(remainder);
}
void swap_ReadOperandCoordinate(SwapCtx &x) {
    const uint32_t packed = x.at<uint8_t>(coordinateAddress(x, x.arg(0), x.arg(1)));
    x.ret((packed & 1u) | (((packed >> 1) & 15u) << 8));
}
SwapReg reg_ReadOperandCoordinate({"libduel_eng.ReadOperandCoordinate", MODULE,
    fn::ReadCoordinate, swap_ReadOperandCoordinate});

void swap_ContainsOperandCoordinate(SwapCtx &x) {
    const uint32_t context = x.arg(0), target = (x.arg(1) & 255u) | ((x.arg(2) & 255u) << 8);
    GuestStack frame(x, 16);
    for (uint32_t i = 0; i < x.at<uint8_t>(context + kOperandCount); ++i) {
        x.ret(1); // loop predicate is in r2 at the call
        if (contextCall(x, fn::ReadCoordinate, context, i, x.arg(2), x.arg(3)) == target) {
            x.ret(1);
            return;
        }
    }
    x.ret(0);
}
SwapReg reg_ContainsOperandCoordinate({"libduel_eng.ContainsOperandCoordinate", MODULE,
    fn::ContainsCoordinate, swap_ContainsOperandCoordinate});
} // namespace
