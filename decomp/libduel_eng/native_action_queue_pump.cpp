/* EU staged action-queue pump; native dispatch and transport remain
 * engine-owned. */
#include "callback_frame.h"
#include "native_call.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
using ctx::callAt;
namespace fn {
constexpr uint32_t IsBusy = offsetOf(0x09F62DD0);
constexpr uint32_t AlternatePump = offsetOf(0x09F39790);
constexpr uint32_t CopyPacket = offsetOf(0x09F62E50);
constexpr uint32_t TransportPacket = offsetOf(0x09F5B280);
constexpr uint32_t Dispatch = offsetOf(0x09F390C4);
constexpr uint32_t ProcessQueue48178 = offsetOf(0x09EB3978);
} // namespace fn
struct ActionPacket {
  uint32_t unknown00, unknown04;
};
struct QueueState {
  uint32_t pendingCount, busy, consumerPhase, unknown0C;
};
static_assert(sizeof(ActionPacket) == 8);
static_assert(sizeof(QueueState) == 16 && offsetof(QueueState, busy) == 4 &&
              offsetof(QueueState, consumerPhase) == 8 &&
              offsetof(QueueState, unknown0C) == 12);
enum class PumpStage : uint32_t { Fetch = 0, Dispatch = 1, Complete = 2 };
constexpr uint32_t kActivePacket = 0x10D0C0;
constexpr uint32_t kQueueState = 0x10D8C8;
constexpr uint32_t kFlags = 0x10C9D0, kTransport = 0x111C7C;
constexpr uint32_t kPumpStage = 0x111CF4, kCompletionMode = 0x10C088;
constexpr uint32_t kAlternateFlag = 1u << 2, kCompletionFlag = 1u << 3;
constexpr uint32_t kTransportCode = 7, kModeWithCompletionCall = 3;
using ctx::upperAddress;
QueueState &queue(SwapCtx &x) { return x.at<QueueState>(x.addr(kQueueState)); }
uint8_t &flags(SwapCtx &x) { return x.at<uint8_t>(x.addr(kFlags)); }
uint32_t &stage(SwapCtx &x) { return x.at<uint32_t>(x.addr(kPumpStage)); }
void copyPacket(SwapCtx &x, uint32_t destination, uint32_t source,
                uint32_t returnOffset) {
  x.c->r[4] = destination;
  x.c->r[5] = source;
  x.c->r[6] = sizeof(ActionPacket);
  callAt(x, fn::CopyPacket, returnOffset);
}
/** Promote one pending packet and compact remaining packets, in native order.
 * Reload the pending count after the first copy and after every shift. A native
 * copy boundary may change it; do not capture one host count for the loop.
 * Preserve unsigned loop comparisons and wrapping decrement/address arithmetic.
 * The producer bounds ordinary queues to 256, but this consumer adds no new
 * corrupt-count guard. It does not erase the final unused packet bytes. */
void fetchPacket(SwapCtx &x) {
  copyPacket(x, x.addr(kActivePacket),
             x.addr(kActivePacket + sizeof(ActionPacket)),
             offsetOf(0x09F3992C));
  x.c->r[16] = 0;
  queue(x).pendingCount -= 1u;
  while (true) {
    x.ret(x.c->r[16] < queue(x).pendingCount);
    if (!x.c->r[2])
      break;
    x.c->r[3] = x.addr(kActivePacket);
    const auto destination =
        x.c->r[3] + (x.c->r[16] + 1u) * sizeof(ActionPacket);
    x.ret(x.c->r[3] + (x.c->r[16] + 1u) * sizeof(ActionPacket));
    copyPacket(x, destination, x.c->r[2] + sizeof(ActionPacket),
               offsetOf(0x09F39970));
    ++x.c->r[16];
  }
  x.c->r[4] = flags(x);
  x.c->r[5] = 1;
  x.c->r[3] = x.c->r[4] | kCompletionFlag;
  flags(x) = uint8_t(x.c->r[3]);
  queue(x).busy = 1;
  x.ret(ctx::word(x, kTransport));
  if (x.c->r[2]) {
    x.c->r[4] = kTransportCode;
    x.c->r[5] = UINT32_MAX;
    x.c->r[6] = x.addr(kActivePacket);
    x.c->r[7] = sizeof(ActionPacket);
    callAt(x, fn::TransportPacket, offsetOf(0x09F399DC));
    x.c->r[4] = flags(x);
    flags(x) = uint8_t(x.c->r[4] & ~kCompletionFlag);
  }
  queue(x).consumerPhase = 0;
  queue(x).unknown0C = 0;
  x.c->r[3] = stage(x) + 1u;
  stage(x) = x.c->r[3];
  x.ret(upperAddress(x, kPumpStage));
}
/** Complete the handshake only when flag bit3 is set. Otherwise hold this
 * stage and return one. Reset the stage before testing fresh pending count;
 * no next packet is fetched in this invocation. Empty mode3 may notify the
 * native completion boundary, but only when the fresh busy word is zero. */
void finishPacket(SwapCtx &x) {
  x.ret((flags(x) & kCompletionFlag) != 0);
  if (!x.c->r[2])
    return x.ret(1);
  stage(x) = 0;
  x.ret(queue(x).pendingCount);
  if (x.c->r[2])
    return x.ret(1);
  x.c->r[3] = ctx::word(x, kCompletionMode);
  x.ret(kModeWithCompletionCall);
  if (x.c->r[3] != kModeWithCompletionCall)
    return x.ret(0);
  x.ret(queue(x).busy);
  if (x.c->r[2])
    return x.ret(0);
  x.c->r[4] = 0;
  callAt(x, fn::ProcessQueue48178, offsetOf(0x09F39AB8));
  x.ret(1);
}
/** Execute one complete EU pump invocation, with native fallthrough stages.
 * Global busy returns one first. Alternate transport+flag bit2 delegates and
 * returns its native result. Otherwise fetch, dispatch or completion is chosen
 * by the initial stage word; unknown words return zero. Fetch and successful
 * dispatch fall through even if a callee changes the stage word in memory:
 * increments reload that fresh word, but do not redispatch based on its value.
 * Busy dispatch retains the active packet and returns one. Calls may mutate
 * queue, packet, flags and stages; preserve all such effects, r2/r3 residues,
 * residual arguments, guest return sites and the 16-byte saved-s0/ra frame.
 * No retry worker, transport acknowledgement or once-only consumer is added. */
void pumpNativeActionQueue(SwapCtx &x) {
  CallbackFrame<1> frame(x);
  x.c->r[4] = 0;
  callAt(x, fn::IsBusy, offsetOf(0x09F39890));
  if (x.c->r[2])
    return x.ret(1);
  x.ret(ctx::word(x, kTransport));
  if (x.c->r[2]) {
    x.ret((flags(x) & kAlternateFlag) != 0);
    if (x.c->r[2]) {
      callAt(x, fn::AlternatePump, offsetOf(0x09F398CC));
      return;
    }
  }
  const auto initialStage = stage(x);
  x.c->r[3] = initialStage;
  x.ret(uint32_t(PumpStage::Complete));
  if (initialStage == uint32_t(PumpStage::Complete))
    return finishPacket(x);
  x.ret(uint32_t(PumpStage::Dispatch));
  if (initialStage != uint32_t(PumpStage::Dispatch)) {
    if (initialStage != uint32_t(PumpStage::Fetch))
      return x.ret(0);
    x.ret(queue(x).pendingCount);
    if (!x.c->r[2])
      return x.ret(0);
    fetchPacket(x);
  }
  callAt(x, fn::Dispatch, offsetOf(0x09F39A2C));
  x.ret(queue(x).busy);
  if (x.c->r[2])
    return x.ret(1);
  x.c->r[3] = stage(x) + 1u;
  stage(x) = x.c->r[3];
  finishPacket(x);
}
SwapReg reg({"libduel_eng.PumpNativeActionQueue", "libduel_eng",
             offsetOf(0x09F3987C), pumpNativeActionQueue});
} // namespace
