/* EU deferred envelopes. Provider ownership and queue completion stay native.
 */
#include "callback_frame.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
// Exact module-local import thunks retain the original call boundary and ABI.
constexpr uint32_t Settings = 0xFBC90, StartRequest = 0xFBCA0;
constexpr uint32_t Clear = 0xFA278, Copy = 0xFA288;
constexpr uint32_t Classify = 0xF04C8, MapRoute = 0xF6CA0;
constexpr uint32_t QueryFC8A0 = 0xFC8A0, QueryFC8F8 = 0xFC8F8;
constexpr uint32_t Submit = 0xFC858, Provider = 0xFC868, Select = 0xF66C8;
} // namespace fn
struct Envelope {
  uint8_t unknown00[4];
  uint8_t type, route, mask, queryF8, queryA0, sequence;
  uint8_t unknown0A[2];
  uint32_t length;
  uint8_t payload[240];
};
struct SettingsRouteRecord {
  uint8_t unknown00[296];
  uint16_t unknown128;
  uint8_t unknown12A[98];
};
static_assert(sizeof(SettingsRouteRecord) == 396 &&
              offsetof(SettingsRouteRecord, unknown128) == 296);
enum class EnvelopeRoute : uint32_t { All = 0, LocalSlot = 1, MappedSlot = 2 };
constexpr uint32_t kEnvelopeType = 6;
constexpr uint8_t kAllSlotsMask = 15;
struct Snapshot {
  uint8_t unknown00[12];
  uint32_t length;
  uint8_t payload[244];
};
static_assert(sizeof(Envelope) == 256 && offsetof(Envelope, length) == 12 &&
              offsetof(Envelope, payload) == 16 &&
              offsetof(Envelope, mask) == 6);
static_assert(sizeof(Snapshot) == 260 && offsetof(Snapshot, length) == 12 &&
              offsetof(Snapshot, payload) == 16);
struct SubmissionLayout {
  uint8_t unknown00[12];
  uint32_t savedS0, savedS1, savedS2, savedS3, savedRa;
  Envelope envelope;
};
static_assert(sizeof(SubmissionLayout) == 288 &&
              offsetof(SubmissionLayout, savedRa) == 28 &&
              offsetof(SubmissionLayout, envelope) == 32);
class SubmissionFrame {
  SwapCtx &x_;
  GuestStack stack_;

public:
  explicit SubmissionFrame(SwapCtx &x)
      : x_(x), stack_(x, sizeof(SubmissionLayout)) {
    auto &s = layout();
    s.savedRa = x.c->r[31];
    s.savedS3 = x.c->r[19];
    s.savedS2 = x.c->r[18];
    s.savedS1 = x.c->r[17];
    s.savedS0 = x.c->r[16];
  }
  SubmissionFrame(const SubmissionFrame &) = delete;
  SubmissionFrame &operator=(const SubmissionFrame &) = delete;
  SubmissionLayout &layout() { return x_.at<SubmissionLayout>(stack_.addr()); }
  uint32_t envelopeAddress() const {
    return stack_.addr() + offsetof(SubmissionLayout, envelope);
  }
  ~SubmissionFrame() {
    const auto &s = layout();
    x_.c->r[31] = s.savedRa;
    x_.c->r[19] = s.savedS3;
    x_.c->r[18] = s.savedS2;
    x_.c->r[17] = s.savedS1;
    x_.c->r[16] = s.savedS0;
  }
};
constexpr uint32_t kRouteSlot = 0x111D38, kSequence = 0x112280;
constexpr uint32_t kSnapshots = 0x111E40, kActive = 0x111D30;
// Native LUI residue for a relocated signed-low address pair.
uint32_t upperAddress(SwapCtx &x, uint32_t offset) {
  return (x.addr(offset) + 0x8000u) & 0xFFFF0000u;
}
void callAt(SwapCtx &x, uint32_t callee, uint32_t returnOffset) {
  x.c->r[31] = x.addr(returnOffset);
  ctx::call(x, callee);
}
void copyAt(SwapCtx &x, uint32_t destination, uint32_t source, uint32_t length,
            uint32_t returnOffset) {
  x.c->r[4] = destination;
  x.c->r[5] = source;
  x.c->r[6] = length;
  callAt(x, fn::Copy, returnOffset);
}
/** Construct one type-6 envelope in the native 288-byte guest frame.
 * Classification uses the readable input halfword even when length is zero.
 * Route 0 addresses mask 15; route 1 suppresses submission when the signed
 * local slot equals QueryFC8A0; route 2 uses the settings record selected by
 * MapRoute. Unknown route bytes keep the cleared mask. All shifts mask their
 * count to five bits and all stored header fields truncate to native widths.
 * The sequence advances before payload copy/submission, modulo 256. Return 1
 * means the submit boundary was called, regardless of its returned value.
 * No capacity/null check is invented: the original accepts an unchecked byte
 * length and forwards it to native memcpy, including out-of-frame lengths.
 * Saved registers, frame bytes, return sites and scratch state at every native
 * boundary remain observable. Import/provider semantics are not implemented. */
void submitDeferredCommandEnvelope(SwapCtx &x) {
  SubmissionFrame frame(x);
  x.c->r[19] = x.arg(0);
  x.c->r[18] = x.arg(1);
  x.c->r[17] = frame.envelopeAddress();
  auto &header = frame.layout().envelope;
  callAt(x, fn::Settings, offsetOf(0x09F620D4));
  x.c->r[16] = x.c->r[2];
  callAt(x, fn::StartRequest, offsetOf(0x09F620DC));
  x.c->r[4] = x.c->r[17];
  x.c->r[5] = 0;
  x.c->r[6] = sizeof(Envelope);
  callAt(x, fn::Clear, offsetOf(0x09F620EC));
  x.ret(kEnvelopeType);
  header.type = kEnvelopeType;
  x.c->r[4] = x.at<uint16_t>(x.c->r[19]);
  callAt(x, fn::Classify, offsetOf(0x09F620FC));
  header.route = uint8_t(x.c->r[2]);
  x.c->r[4] = uint32_t(int32_t(int8_t(x.c->r[2])));
  x.ret(uint32_t(EnvelopeRoute::MappedSlot));
  if (x.c->r[4] == uint32_t(EnvelopeRoute::MappedSlot)) {
    callAt(x, fn::QueryFC8F8, offsetOf(0x09F6215C));
    x.c->r[4] = x.c->r[2] ^ 1u;
    callAt(x, fn::MapRoute, offsetOf(0x09F62164));
    x.c->r[3] = x.c->r[2] * 33u;
    x.ret(x.c->r[16] + x.c->r[3] * 12u);
    x.c->r[3] = x.at<SettingsRouteRecord>(x.c->r[2]).unknown128;
    x.ret(1u << (x.c->r[3] & 31u));
    header.mask = uint8_t(x.c->r[2]);
  } else {
    x.c->r[3] = uint32_t(EnvelopeRoute::LocalSlot);
    if (x.c->r[4] == uint32_t(EnvelopeRoute::LocalSlot)) {
      x.ret(upperAddress(x, kRouteSlot));
      x.c->r[16] = uint32_t(int32_t(x.at<int8_t>(x.addr(kRouteSlot))));
      x.ret(1u << (x.c->r[16] & 31u));
      header.mask = uint8_t(x.c->r[2]);
      callAt(x, fn::QueryFC8A0, offsetOf(0x09F62144));
      if (x.c->r[16] == x.c->r[2])
        return x.ret(0);
    } else if (!x.c->r[4]) {
      x.ret(kAllSlotsMask);
      header.mask = kAllSlotsMask;
    }
  }
  callAt(x, fn::QueryFC8F8, offsetOf(0x09F62194));
  header.queryF8 = uint8_t(x.c->r[2]);
  callAt(x, fn::QueryFC8A0, offsetOf(0x09F6219C));
  header.queryA0 = uint8_t(x.c->r[2]);
  x.ret(upperAddress(x, kSequence));
  x.c->r[3] = x.at<uint8_t>(x.addr(kSequence));
  header.sequence = uint8_t(x.c->r[3]);
  x.c->r[3] += 1u;
  x.at<uint8_t>(x.addr(kSequence)) = uint8_t(x.c->r[3]);
  header.length = x.c->r[18];
  copyAt(x, x.c->r[17] + offsetof(Envelope, payload), x.c->r[19], x.c->r[18],
         offsetOf(0x09F621CC));
  x.c->r[5] = x.c->r[18] + 12u;
  x.c->r[4] = x.c->r[17] + 4u;
  callAt(x, fn::Submit, offsetOf(0x09F621D8));
  x.ret(1);
}
/** Snapshot four provider results with exactly 260-byte native copies, then
 * ask the native selector for a signed index. A negative result returns zero
 * after all snapshot and selector effects. Otherwise copy the selected record
 * to active storage and its payload to the caller's saved output pointer.
 * Reload the selected length after each copy: a callee may mutate the header,
 * so the final result need not equal the prior copy length. The observed four
 * reads establish neither provider capacity nor a 260-byte provider stride.
 * No positive-index validation is added; bounded tests allocate indices 0..3.
 * The native selector, memcpy semantics, residual registers and persistent
 * guest stack bytes remain part of the call contract. */
void receiveDeferredCommandEnvelope(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  x.c->r[17] = x.arg(0);
  x.c->r[16] = 0;
  do {
    x.c->r[4] = x.c->r[16];
    callAt(x, fn::Provider, offsetOf(0x09F62218));
    const auto source = x.c->r[2];
    x.c->r[3] = x.c->r[16] * uint32_t(sizeof(Snapshot));
    x.ret(x.addr(kSnapshots));
    copyAt(x, x.c->r[2] + x.c->r[3], source, sizeof(Snapshot),
           offsetOf(0x09F6223C));
    ++x.c->r[16];
    x.ret(ctx::signedValue(x.c->r[16]) < 4);
  } while (x.c->r[2]);
  callAt(x, fn::Select, offsetOf(0x09F62254));
  if (ctx::signedValue(x.c->r[2]) < 0)
    return x.ret(0);
  x.c->r[3] = x.c->r[2] * uint32_t(sizeof(Snapshot));
  x.ret(x.addr(kSnapshots));
  x.c->r[16] = x.c->r[2] + x.c->r[3];
  copyAt(x, x.addr(kActive), x.c->r[16], sizeof(Snapshot),
         offsetOf(0x09F6228C));
  const auto length = x.at<Snapshot>(x.c->r[16]).length;
  copyAt(x, x.c->r[17], x.c->r[16] + offsetof(Snapshot, payload), length,
         offsetOf(0x09F6229C));
  x.ret(x.at<Snapshot>(x.c->r[16]).length);
}
SwapReg submit({"libduel_eng.SubmitDeferredCommandEnvelope", "libduel_eng",
                offsetOf(0x09F620AC), submitDeferredCommandEnvelope});
SwapReg receive({"libduel_eng.ReceiveDeferredCommandEnvelope", "libduel_eng",
                 offsetOf(0x09F621F8), receiveDeferredCommandEnvelope});
} // namespace
