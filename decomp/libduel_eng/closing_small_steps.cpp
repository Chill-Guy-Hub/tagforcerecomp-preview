/* Three EU small steps: a statistic difference, a flag-gated request result and a
 * packed command-49 publisher. See docs/tf1effects/CLOSING_SMALL_STEPS.md. */
#include "callback_frame.h"
#include "duel_data.h"
#include "native_call.h"

namespace {
using namespace duel_eng;
namespace fn {
constexpr uint32_t CalculateFieldCardStatistics = offsetOf(0x09F56DA8);
constexpr uint32_t RequestWithPointer = offsetOf(0x09F17138);
constexpr uint32_t PublishCommand = offsetOf(0x09F62D88);
} // namespace fn
namespace site {
constexpr uint32_t Statistics = 0x09E7E874, Request = 0x09F17908;
}

constexpr uint32_t kFrameBytes = 64, kSavedReturnInFrame = 12;
constexpr uint32_t kOutputInFrame = 20;
constexpr uint32_t kAttackInOutput = 0x14, kDefenseInOutput = 0x18;
constexpr uint32_t kRequestAccepted = 2048;
constexpr uint32_t kCommand49 = 49, kSelectorTen = 10;
constexpr uint32_t kNibble = 0xF, kByte = 0xFF, kLow16 = 0xFFFF;

/** Output of the field-statistics calculator: only the two statistics used here
 * are named; the rest of the buffer is left as the calculator wrote it. */
struct StatisticsOutput {
    uint8_t unknown00[kAttackInOutput];
    uint32_t attack;
    uint32_t defense;
};
static_assert(offsetof(StatisticsOutput, attack) == kAttackInOutput);
static_assert(offsetof(StatisticsOutput, defense) == kDefenseInOutput);

/** Calculated defense minus calculated attack of (player, position). The
 * original keeps the return address at +12 of its 64-byte frame and hands the
 * calculator the output buffer at +20. */
void statisticDifference(SwapCtx &x) {
    GuestStack frame(x, kFrameBytes);
    const uint32_t saved = x.c->r[31];
    x.at<uint32_t>(frame.addr() + kSavedReturnInFrame) = saved;
    const uint32_t output = frame.addr() + kOutputInFrame;
    x.c->r[6] = output;
    next_callbacks::callAt(x, fn::CalculateFieldCardStatistics, offsetOf(site::Statistics));
    const StatisticsOutput &stats = x.at<StatisticsOutput>(output);
    x.c->r[3] = stats.defense;
    x.c->r[2] = stats.attack;
    x.c->r[31] = x.at<uint32_t>(frame.addr() + kSavedReturnInFrame);
    x.ret(stats.defense - stats.attack);
}

/** Forwards the optional pointer global with (arg0, arg1, arg2) to the shared
 * request; the result is 2048 when it is nonzero and 0 otherwise. */
void requestAcceptedFlag(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    const uint32_t first = x.arg(0), second = x.arg(1), third = x.arg(2);
    x.c->r[2] = next_callbacks::upperAddress(x, offsetOf(kDuel47DCValuePointer));
    x.c->r[4] = x.at<uint32_t>(x.moved(kDuel47DCValuePointer, kModuleBase));
    x.c->r[5] = first;
    x.c->r[6] = second;
    x.c->r[7] = third;
    next_callbacks::callAt(x, fn::RequestWithPointer, offsetOf(site::Request));
    x.ret(x.c->r[2] ? kRequestAccepted : 0);
}

/** Command 49, selector 10: word0 = argument 0; word1 packs argument 1 (low
 * half) with a byte built from the low nibbles of arguments 2 and 4 and the
 * low byte of argument 3, in that order. Tail-calls the shared publisher. */
void publishSelectorTenNibbles(SwapCtx &x) {
    const uint32_t nibbles = ((x.arg(4) & kNibble) << 4) | (x.arg(2) & kNibble);
    const uint32_t half = (((x.arg(3) & kByte) << 8) | (nibbles & kByte)) & kLow16;
    const uint32_t low = x.arg(1) & kLow16;
    x.c->r[2] = low;
    x.c->r[3] = half << 16;
    x.ret(contextCall(x, fn::PublishCommand, kCommand49, kSelectorTen, x.arg(0), low | (half << 16)));
}

// clang-format off
SwapReg rDiff({"libduel_eng.CalculatedDefenseMinusAttack","libduel_eng",offsetOf(0x09E7E864),statisticDifference});
SwapReg rAccept({"libduel_eng.RequestAcceptedFlag","libduel_eng",offsetOf(0x09F178E4),requestAcceptedFlag});
SwapReg rPublish({"libduel_eng.PublishCommand49Selector10Nibbles","libduel_eng",offsetOf(0x09EB1380),publishSelectorTenNibbles});
// clang-format on
} // namespace
