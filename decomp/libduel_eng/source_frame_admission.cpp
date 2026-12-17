/* EU source-frame admission: numeric card exceptions are verified ID sets. */
#include "callback_frame.h"
#include "card_descriptor.h"
#include "native_call.h"
#include <algorithm>
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
// This queries a registration record's +4 callback, not field position zero.
constexpr uint32_t HasRegistrationCallback = offsetOf(0x09EB5008);
constexpr uint32_t Category = 0xFC108;
} // namespace fn
constexpr std::array<uint16_t, 21> kZeroGroupExceptions{
    5740, 6515, 6134, 5951, 5904, 4818, 5099, 4830, 5396, 4657, 4664,
    4078, 6355, 6219, 6159, 5794, 5298, 5170, 4675, 4355, 5104};
constexpr std::array<uint16_t, 6> kFinalExceptions{6616, 4658, 6063,
                                                   5614, 5389, 5231};
constexpr uint32_t kFirstCategoryException = 6409;
constexpr uint32_t kRejectedFlag = 2, kFirstCategoryFlag = 4;
template <size_t N>
bool contains(const std::array<uint16_t, N> &ids, uint32_t card) {
  return std::find(ids.begin(), ids.end(), card) != ids.end();
}
uint32_t group(SwapCtx &x) {
  return (ctx::sourceHigh(x, x.c->r[16]) >> 4) & 3u;
}
void queryCategory(SwapCtx &x, uint32_t returnAddress) {
  x.c->r[4] = ctx::card(x, x.c->r[16]);
  ctx::callAt(x, fn::Category, offsetOf(returnAddress));
}
/** Optional first category gate. On success retain the original r2/r3 residues
 * for the second query: they are visible to its callee. Read context fields
 * after the first query, including the card ID that may have changed there.
 * Category 2/3 permits group zero or card6409. Other categories permit exactly
 * the 21 listed IDs, and those require group zero. No card metadata is inferred
 * from these literal exceptions. Failure returns zero in the outer caller. */
bool firstCategoryAllows(SwapCtx &x) {
  queryCategory(x, 0x09ED1448);
  x.c->r[3] = x.c->r[2] == 3 ? 3 : 2;
  if (x.c->r[2] == 2 || x.c->r[2] == 3) {
    x.c->r[2] = group(x);
    if (!x.c->r[2])
      return true;
    x.c->r[3] = ctx::card(x, x.c->r[16]);
    x.c->r[2] = kFirstCategoryException;
    return x.c->r[3] == kFirstCategoryException;
  }
  x.c->r[3] = ctx::card(x, x.c->r[16]);
  if (!contains(kZeroGroupExceptions, x.c->r[3]))
    return false;
  x.c->r[2] = group(x);
  return !x.c->r[2];
}
/** Compare the nine context signature bits against the raw source descriptor.
 * The native source position is five bits, with no board-slot bound check;
 * positions 11..31 read later allocated record bytes. A zero card ID does not
 * suppress comparison. Preserve the final r3..r6 and multiply HI/LO residues.
 * This is a physical signature comparison, not card-ID or owner authorization.
 */
void compareSourceSignature(SwapCtx &x) {
  const auto source = ctx::source(x, x.c->r[16]);
  const auto owner = source & 1u;
  const auto record = descriptorPlayerRecord(x, owner);
  const auto position = (source >> 1) & 31u;
  const auto fieldAddress =
      record + (offsetOf(kFieldCardSlots) - offsetOf(kDuelPlayerRecords)) +
      position * kFieldCardSlotStride;
  const auto key = descriptorPhysicalKey(x, fieldAddress);
  const auto signature = (x.at<uint16_t>(x.c->r[16] + 4) >> 6) & 511u;
  x.c->r[3] = key & 1u;
  x.c->r[4] = signature;
  x.c->r[5] = record;
  x.c->r[6] = source;
  x.c->hi = 0;
  x.c->lo = owner * kPlayerRecordStride;
  x.ret(signature == key);
}
/** Test the complete native source-frame admission contract.
 * Byte4 bit1 rejects before any call. A nonzero registration-callback query
 * admits the optional first category gate selected by freshly reloaded bit2.
 * Never reuse that first category result: query the current card again.
 * A final category outside2/3/4 admits immediately; otherwise six exact card
 * IDs or group2 admit, followed by the raw physical signature comparison.
 * Callees may mutate the context and caller-saved registers. The initial
 * rejection bit is deliberately not checked again. Only the original 16-byte
 * save frame is written directly, restoring s0/ra from guest memory. */
void checkSourceFrameAdmission(SwapCtx &x) {
  CallbackFrame<1> frame(x);
  x.c->r[2] = (x.at<uint8_t>(x.arg(0) + 4) & kRejectedFlag) != 0;
  x.c->r[16] = x.arg(0);
  if (x.c->r[2]) {
    x.ret(0);
    return;
  }
  ctx::callAt(x, fn::HasRegistrationCallback, offsetOf(0x09ED1420));
  if (!x.c->r[2]) {
    x.ret(0);
    return;
  }
  x.c->r[2] = (x.at<uint8_t>(x.c->r[16] + 4) & kFirstCategoryFlag) != 0;
  if (x.c->r[2] && !firstCategoryAllows(x)) {
    x.ret(0);
    return;
  }
  queryCategory(x, 0x09ED15C8);
  const auto category = x.c->r[2];
  x.c->r[3] = category == 4 ? 4 : category == 3 ? 3 : 2;
  if (category != 2 && category != 3 && category != 4) {
    x.ret(1);
    return;
  }
  x.c->r[3] = ctx::card(x, x.c->r[16]);
  if (contains(kFinalExceptions, x.c->r[3])) {
    x.ret(1);
    return;
  }
  x.c->r[3] = group(x);
  x.c->r[2] = 2;
  if (x.c->r[3] == 2) {
    x.ret(1);
    return;
  }
  compareSourceSignature(x);
}
SwapReg reg({"libduel_eng.CheckSourceFrameAdmission", "libduel_eng",
             offsetOf(0x09ED13F0), checkSourceFrameAdmission});
} // namespace
