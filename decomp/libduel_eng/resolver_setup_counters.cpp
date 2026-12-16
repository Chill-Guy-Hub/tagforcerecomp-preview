/* EU resolver setup flags/counters. Classification codes remain numeric. */
#include "callback_frame.h"
#include "native_call.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t Classify = 0xFC0F0, Category = 0xFC108;
constexpr uint32_t WriteSetupKey = offsetOf(0x09EB3D74);
constexpr uint32_t AddSetupKey = offsetOf(0x09EB3E88);
} // namespace fn
enum class SetupKey : uint32_t {
  Class22Count = 31,
  Class22ConditionalCount = 32,
  Class23Count = 33,
  Class23ConditionalCount = 34,
  Class22Seen = 57,
  Class23Seen = 58
};
constexpr uint32_t kClass22 = 22, kClass23 = 23;
constexpr uint32_t kSourceSide = 0x10C084;
constexpr uint32_t kCard4804 = 4804;
constexpr uint32_t kPreviousContextBytes = sizeof(EffectContext);
using ctx::callAt;
void queryCard(SwapCtx &x, uint32_t callee, uint32_t returnOffset) {
  x.c->r[4] = ctx::card(x, x.c->r[17]);
  callAt(x, callee, returnOffset);
}
void updateKey(SwapCtx &x, uint32_t callee, SetupKey key,
               uint32_t returnOffset) {
  x.c->r[4] = uint32_t(key);
  x.c->r[5] = 1;
  callAt(x, callee, returnOffset);
}
/** Compute class-23's conditional increment after Category returned one.
 * A signed-positive second argument and different previous owner win immediately.
 * Otherwise card 4804 compares the full turn word with the current owner, and
 * six-bit codes 31..33 override that decision using payload byte21 bit1.
 * Read all context/global fields after the preceding native calls; their
 * mutations are observable. Preserve r3/r4/r6 comparison residues as well as
 * r2, which remains the category result until a later setup-key call. */
void resolveClass23Side(SwapCtx &x) {
  const auto address = x.c->r[17];
  x.c->r[6] = 0;
  if (ctx::signedValue(x.c->r[16]) > 0) {
    x.c->r[4] = ctx::owner(x, address - kPreviousContextBytes);
    x.c->r[3] = ctx::owner(x, address);
    if (x.c->r[4] != x.c->r[3]) {
      x.c->r[6] = x.c->r[5];
      return;
    }
  }
  x.c->r[4] = ctx::card(x, address);
  x.c->r[3] = kCard4804;
  if (x.c->r[4] == kCard4804) {
    x.c->r[3] = ctx::word(x, ctx::kTurnPlayer);
    x.c->r[4] = ctx::owner(x, address);
    x.c->r[6] = x.c->r[3] != x.c->r[4];
  }
  const auto code = ctx::event(x, address);
  x.c->r[4] = code;
  x.c->r[3] = code == 33 ? 33 : code == 32 ? 32 : 31;
  if (code >= 31 && code <= 33) {
    x.c->r[3] = ctx::owner(x, address);
    x.c->r[4] = (ctx::payload21(x, address) >> 1) & 1u;
    x.c->r[6] = x.c->r[4] != x.c->r[3];
  }
}
/** Apply one resolver setup observation, retaining native call ownership.
 * Admit only when module+10C084 equals owner XOR context-byte3 bit6. The
 * original r2 survives an admission failure. First classification 23 sets
 * key58, then group zero increments key33; Category one may increment key34.
 * Otherwise query classification again: result22 sets key57, group zero
 * increments key31, and fresh opposite-side equality plus Category five may
 * increment key32. Do not cache classification, context fields or globals
 * across callees. Calls can change all of them. No synthetic Boolean result
 * is introduced: the native final residual r2 is the caller's result.
 * This is neither idempotent nor transactional; repeated calls add again and
 * counters wrap through their native helpers. The prior 24-byte context must
 * be readable only on the signed-positive-argument Category-one path. */
void applyResolverSetupCounters(SwapCtx &x) {
  CallbackFrame<2> frame(x);
  x.c->r[6] = ctx::word(x, kSourceSide);
  x.c->r[16] = x.arg(1);
  x.c->r[5] = ctx::source(x, x.arg(0));
  x.c->r[3] = ctx::sourceHigh(x, x.arg(0));
  x.c->r[17] = x.arg(0);
  x.c->r[4] = x.c->r[5] & 1u;
  x.c->r[3] = x.c->r[4] ^ ((x.c->r[3] >> 6) & 1u);
  if (x.c->r[6] != x.c->r[3])
    return;
  queryCard(x, fn::Classify, offsetOf(0x09EB3F44));
  x.c->r[3] = kClass23;
  if (x.c->r[2] == kClass23) {
    updateKey(x, fn::WriteSetupKey, SetupKey::Class23Seen,
              offsetOf(0x09EB3F5C));
    x.c->r[3] = (ctx::sourceHigh(x, x.c->r[17]) >> 4) & 3u;
    if (x.c->r[3])
      return;
    updateKey(x, fn::AddSetupKey, SetupKey::Class23Count, offsetOf(0x09EB3F7C));
    queryCard(x, fn::Category, offsetOf(0x09EB3F84));
    x.c->r[5] = 1;
    if (x.c->r[2] != 1)
      return;
    resolveClass23Side(x);
    if (x.c->r[6])
      updateKey(x, fn::AddSetupKey, SetupKey::Class23ConditionalCount,
                offsetOf(0x09EB404C));
    return;
  }
  queryCard(x, fn::Classify, offsetOf(0x09EB405C));
  x.c->r[3] = kClass22;
  if (x.c->r[2] != kClass22)
    return;
  updateKey(x, fn::WriteSetupKey, SetupKey::Class22Seen, offsetOf(0x09EB4074));
  x.c->r[3] = (ctx::sourceHigh(x, x.c->r[17]) >> 4) & 3u;
  if (x.c->r[3])
    return;
  updateKey(x, fn::AddSetupKey, SetupKey::Class22Count, offsetOf(0x09EB4094));
  x.c->r[4] = ctx::word(x, ctx::kTurnPlayer);
  x.c->r[3] = ctx::word(x, kSourceSide) ^ 1u;
  if (x.c->r[4] != x.c->r[3])
    return;
  queryCard(x, fn::Category, offsetOf(0x09EB40B8));
  x.c->r[3] = 5;
  if (x.c->r[2] == 5)
    updateKey(x, fn::AddSetupKey, SetupKey::Class22ConditionalCount,
              offsetOf(0x09EB40D0));
}
SwapReg reg({"libduel_eng.ApplyResolverSetupCounters", "libduel_eng",
             offsetOf(0x09EB3EFC), applyResolverSetupCounters});
} // namespace
