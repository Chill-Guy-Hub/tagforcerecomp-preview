/* EU callbacks related to metadata, player counts and native preparation. */
#include "callback_frame.h"
#include "card_descriptor.h"
#include "native_call.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t PropertyFC160 = 0xFC160;
constexpr uint32_t RequestBE1CC = offsetOf(0x09F299CC);
constexpr uint32_t Coordinate13 = offsetOf(0x09F240B4);
constexpr uint32_t Request2DC04 = offsetOf(0x09E99404);
constexpr uint32_t LookupRow = offsetOf(0x09EB4574);
constexpr uint32_t Prepare = offsetOf(0x09EB4870);
constexpr uint32_t QueryC310C = offsetOf(0x09F2E90C);
constexpr uint32_t Finish = offsetOf(0x09F2BDF8);
constexpr uint32_t RequestBEBFC = offsetOf(0x09F2A3FC);
constexpr uint32_t Protocol26 = offsetOf(0x09F28AB0);
constexpr uint32_t Next67910 = offsetOf(0x09ED3110);
constexpr uint32_t ResolveCoordinate = offsetOf(0x09F42E1C);
constexpr uint32_t RequestC31CC = offsetOf(0x09F2E9CC);
} // namespace fn
constexpr uint32_t kMetadata = 0x110458, kPreparing = 0x10CFA0;
constexpr uint32_t kCard5312 = 5312;
struct MetadataContext {
  uint8_t unknown00[20];
  uint16_t key;
};
struct PreparationRow {
  uint8_t unknown00[8];
  uint32_t slot1;
};
static_assert(offsetof(MetadataContext, key) == 20);
static_assert(offsetof(PreparationRow, slot1) == 8);

/** Query the original property only for event8. Use the context's masked9-bit
 * metadata key and exact card halfword, preserving the property's full result.
 */
void queryPropertyFC160ForEvent8(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[3] = ctx::event(x, x.arg(0));
  if (x.c->r[3] != 8) {
    x.ret(0);
    return;
  }
  x.c->r[3] = (x.at<MetadataContext>(x.arg(0)).key & 511u) * 4u;
  x.ret(x.at<uint16_t>(x.addr(kMetadata) + x.c->r[3]));
  x.c->r[4] = x.c->r[2] & kDescriptorIdMask;
  ctx::callAt(x, fn::PropertyFC160, offsetOf(0x09EE019C));
}

/** Card5312 with source-byte bits4..7 clear forwards halfword4>>1 to the
 * previous context's owner. Only that selected path reads previous. Return0. */
void dispatchCard5312Field4(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const uint32_t current = x.arg(0), previous = x.arg(1);
  x.c->r[3] = ctx::card(x, current);
  if (x.c->r[3] == kCard5312 && (ctx::source(x, current) & 0xF0u) == 0) {
    x.c->r[3] = ctx::source(x, previous);
    x.ret(x.at<ctx::SourceHeader>(current).serialFlags);
    x.c->r[4] = x.c->r[3] & 1u;
    x.c->r[5] = x.c->r[2] >> 1;
    ctx::callAt(x, fn::RequestBE1CC, offsetOf(0x09EF81FC));
  }
  x.ret(0);
}

/** Select the opposite record via1-fullOwner and pass that full wrapped owner
 * to coordinate13 only when its deck count is nonzero. Empty path retains r2.
 */
void requestOppositeCoordinate13(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[4] = 1u - x.arg(0);
  const uint32_t stride = (x.c->r[4] & 1u) * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = stride;
  x.c->r[5] = stride;
  x.c->r[3] =
      x.at<uint32_t>(descriptorPlayerRecord(x, x.c->r[4]) + kRecordDeckCount);
  if (x.c->r[3]) {
    x.c->r[5] = 13;
    x.c->r[6] = 0;
    ctx::callAt(x, fn::Coordinate13, offsetOf(0x09F1D54C));
  }
}

/** Test the opposite deck while retaining ORIGINAL full arg0 for request7.
 * It receives zero args2/3. The stride remains in HI/LO and empty-path arg1. */
void request7WhenOppositeDeckNonempty(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  const uint32_t stride = ((1u - x.arg(0)) & 1u) * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = stride;
  x.c->r[5] = stride;
  x.c->r[3] = x.at<uint32_t>(x.moved(kDuelPlayerRecords, kModuleBase) + stride +
                             kRecordDeckCount);
  if (x.c->r[3]) {
    x.c->r[5] = 7;
    x.c->r[6] = 0;
    x.c->r[7] = 0;
    ctx::callAt(x, fn::Request2DC04, offsetOf(0x09E99798));
  }
}

/** Require row+8, then bracket preparation with preparing=1 and0. The dispatch
 * argument comes from LIVE r9 after lookup. Missing row/slot returnsFFFFFFFF.
 * The final flag always becomes0, including a nonzero previous flag value. */
void prepareWhenRegistrySlot1Exists(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[9] = x.arg(0);
  ctx::callAt(x, fn::LookupRow, offsetOf(0x09EB482C));
  if (!x.c->r[2]) {
    x.ret(0xFFFFFFFFu);
    return;
  }
  x.c->r[5] = x.at<PreparationRow>(x.c->r[2]).slot1;
  if (!x.c->r[5]) {
    x.ret(0xFFFFFFFFu);
    return;
  }
  x.c->r[3] = 1;
  x.ret(ctx::upperAddress(x, kPreparing));
  x.c->r[4] = x.c->r[9];
  x.at<uint32_t>(x.addr(kPreparing)) = 1;
  ctx::callAt(x, fn::Prepare, offsetOf(0x09EB4854));
  x.c->r[3] = ctx::upperAddress(x, kPreparing);
  x.at<uint32_t>(x.addr(kPreparing)) = 0;
}

/** Query the current context's9-bit serial with mode1. Positive or negative
 * nonzero return triggers Finish with a FRESH context owner. Return0 always. */
void finishAfterSerialQuery(SwapCtx &x) {
  CallbackFrame<1> frame(x);
  const uint32_t context = x.arg(0);
  const uint32_t serialFlags = x.at<ctx::SourceHeader>(context).serialFlags;
  x.c->r[3] = ctx::source(x, context);
  x.c->r[16] = context;
  x.ret(serialFlags << 17);
  x.c->r[4] = x.c->r[3] & 1u;
  x.c->r[5] = (serialFlags >> 6) & 511u;
  x.c->r[6] = 1;
  ctx::callAt(x, fn::QueryC310C, offsetOf(0x09F008A8));
  if (x.c->r[2]) {
    x.ret(ctx::source(x, context));
    x.c->r[4] = x.c->r[2] & 1u;
    ctx::callAt(x, fn::Finish, offsetOf(0x09F008BC));
  }
  x.ret(0);
}

/** Request the wrapped difference7-oppositeHandCount. Preserve full unsigned
 * subtraction and native stride residues, with r2=7 at the boundary. Return0.
 */
void requestOppositeHandDifference7(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[4] = 1u - ctx::owner(x, x.arg(0));
  const uint32_t stride = x.c->r[4] * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = stride;
  x.c->r[3] =
      x.at<uint32_t>(descriptorPlayerRecord(x, x.c->r[4]) + kRecordHandCount);
  x.ret(7);
  x.c->r[5] = 7u - x.c->r[3];
  ctx::callAt(x, fn::RequestBEBFC, offsetOf(0x09F014FC));
  x.ret(0);
}

/** Add1 to opposite LP with32-bit wrap, then apply the original arithmetic
 * right shift to the signed word. The full signed half reaches protocol26.
 * Saturation/packet behavior remain owned by that original callee. Return0. */
void queueOppositeLifeArithmeticHalf(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[4] = 1u - ctx::owner(x, x.arg(0));
  const uint32_t stride = x.c->r[4] * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = stride;
  x.c->r[3] = stride;
  const uint32_t adjusted =
      x.at<uint32_t>(descriptorPlayerRecord(x, x.c->r[4])) + 1u;
  x.ret(adjusted);
  x.c->r[5] = (adjusted >> 1) | (adjusted & 0x80000000u);
  ctx::callAt(x, fn::Protocol26, offsetOf(0x09F60808));
  x.ret(0);
}

/** Reject owner-state bit16, otherwise call Next67910 with original context
 * and arg1. Arg2 becomes the low owner bit. Rejection returns0. */
void dispatchWhenOwnerStateBit16Clear(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[6] = ctx::owner(x, x.arg(0));
  const uint32_t stride = x.c->r[6] * kPlayerRecordStride;
  x.c->hi = 0;
  x.c->lo = stride;
  x.c->r[3] = stride;
  x.ret(
      (x.at<DuelPlayerStateFlags>(descriptorPlayerRecord(x, x.c->r[6])).flags >>
       16) &
      1u);
  if (x.c->r[2]) {
    x.ret(0);
    return;
  }
  ctx::callAt(x, fn::Next67910, offsetOf(0x09EE1600));
}

/** Signed-negative coordinate index preserves incoming r2 and makes no call.
 * Other indices resolve coordinate11 then request destination14, forwarding
 * the returned guest address and normalized arg2 plus fixed args4=1/arg5=0. */
void requestDestination14FromCoordinate11(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  const uint32_t owner = x.arg(0), index = x.arg(1), flag = x.arg(2);
  x.c->r[17] = owner;
  if (static_cast<int32_t>(index) < 0)
    return;
  x.c->r[16] = flag != 0;
  x.c->r[6] = index;
  x.c->r[5] = 11;
  ctx::callAt(x, fn::ResolveCoordinate, offsetOf(0x09F2F010));
  x.c->r[4] = owner;
  x.c->r[5] = x.c->r[2];
  x.c->r[6] = x.c->r[16];
  x.c->r[7] = 14;
  x.c->r[8] = 1;
  x.c->r[9] = 0;
  ctx::callAt(x, fn::RequestC31CC, offsetOf(0x09F2F02C));
}

// clang-format off
SwapReg reg_Metadata({"libduel_eng.QueryPropertyFC160ForEvent8", "libduel_eng", offsetOf(0x09EE0158), queryPropertyFC160ForEvent8});
SwapReg reg_Card({"libduel_eng.DispatchCard5312Field4", "libduel_eng", offsetOf(0x09EF81BC), dispatchCard5312Field4});
SwapReg reg_Deck13({"libduel_eng.RequestOppositeCoordinate13", "libduel_eng", offsetOf(0x09F1D508), requestOppositeCoordinate13});
SwapReg reg_Deck7({"libduel_eng.Request7WhenOppositeDeckNonempty", "libduel_eng", offsetOf(0x09E99750), request7WhenOppositeDeckNonempty});
SwapReg reg_Prepare({"libduel_eng.PrepareWhenRegistrySlot1Exists", "libduel_eng", offsetOf(0x09EB481C), prepareWhenRegistrySlot1Exists});
SwapReg reg_Serial({"libduel_eng.FinishAfterSerialQuery", "libduel_eng", offsetOf(0x09F0087C), finishAfterSerialQuery});
SwapReg reg_Hand({"libduel_eng.RequestOppositeHandDifference7", "libduel_eng", offsetOf(0x09F014B8), requestOppositeHandDifference7});
SwapReg reg_Life({"libduel_eng.QueueOppositeLifeArithmeticHalf", "libduel_eng", offsetOf(0x09F607C4), queueOppositeLifeArithmeticHalf});
SwapReg reg_Bit16({"libduel_eng.DispatchWhenOwnerStateBit16Clear", "libduel_eng", offsetOf(0x09EE15B4), dispatchWhenOwnerStateBit16Clear});
SwapReg reg_Coordinate({"libduel_eng.RequestDestination14FromCoordinate11", "libduel_eng", offsetOf(0x09F2EFE8), requestDestination14FromCoordinate11});
// clang-format on
} // namespace
