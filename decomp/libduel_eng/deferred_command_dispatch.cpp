/* EU deferred-command receiver. Native command numbers are protocol contracts.
 */
#include "callback_frame.h"
#include "card_descriptor.h"
#include "native_call.h"
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t Receive = offsetOf(0x09F621F8), Ready = offsetOf(0x09F620A4);
constexpr uint32_t PollDone = offsetOf(0x09F5BC68),
                   Account = offsetOf(0x09F5B110);
constexpr uint32_t Reply = offsetOf(0x09F5B0DC),
                   Reset45BC0 = offsetOf(0x09EB13C0);
constexpr uint32_t Copy = offsetOf(0x09F62E50),
                   FinalizeAction = offsetOf(0x09E8CDB8);
constexpr uint32_t PublishNotification = offsetOf(0x09F15694);
constexpr uint32_t Mode0 = offsetOf(0x09F2C210), Mode1 = offsetOf(0x09F2C0C4),
                   Mode2 = offsetOf(0x09F2C174);
constexpr uint32_t Operation314B8 = offsetOf(0x09E9CCB8),
                   Operation49BB0 = offsetOf(0x09EB53B0);
constexpr uint32_t Operation2DC28 = offsetOf(0x09E99428),
                   EnqueueAction = offsetOf(0x09F39070);
constexpr uint32_t CardPredicate = 0xFC150, Setup = offsetOf(0x09EB3EFC),
                   Admission = offsetOf(0x09ED13F0);
} // namespace fn
constexpr uint32_t kFlags = 0x10C9D0, kFlags1 = kFlags + 1, kStaging = 0x10C6D0,
                   kPayload = kStaging + 2;
constexpr uint32_t kCommon = 0x10C9E0, kFrameBase = 0x10CCE0,
                   kFrameCount = 0x10CE60, kFrameIndex = 0x10CE64;
constexpr uint32_t kPhase = 0x10CF88, kDone = 0x111C80, kSide = 0x10C084,
                   kModes = 0x10C088;
constexpr uint32_t kPendingCount = 0x10CFB0, kCodes = 0x10CFB8,
                   kPayloads = 0x10CFD8;
constexpr uint32_t kUnknownD068 = 0x10D068, kUnknownD070 = 0x10D070,
                   kUnknownD074 = 0x10D074;
constexpr uint32_t kUnknownCD8 = 0x111CD8, kUnknownCF8 = 0x111CF8,
                   kUnknownD1C = 0x111D1C;
constexpr uint32_t kAction = 0x10D0A4, kTable = 0x10A5D0, kFrameBytes = 24;
constexpr uint32_t kMetadataByteOffset = 0x1F6D;
constexpr uint32_t kProtocol1AByte = 14, kProtocol1CByte = 13,
                   kProtocol18Byte = 15;
constexpr uint32_t kSerialFieldOffset = offsetof(EffectContext, serialAndFlags);
static_assert(sizeof(EffectContext) == kFrameBytes && kSerialFieldOffset == 4);
struct NotificationWireRow {
  uint16_t code, low, high;
};
static_assert(sizeof(NotificationWireRow) == 6 &&
              offsetof(NotificationWireRow, high) == 4);
/** Read one fresh, two-byte-aligned wire halfword; never cache across calls. */
uint16_t half(SwapCtx &x, uint32_t index) {
  return x.at<uint16_t>(x.addr(kPayload) + index * 2);
}
/** Native24-byte frame addressing with unsigned32-bit wrap and no new guard. */
uint32_t frameAddress(SwapCtx &x, uint32_t index) {
  return x.addr(kFrameBase) + index * kFrameBytes;
}
/** Convert an audited EU return site to the current module copy; retain args.
 */
void invoke(SwapCtx &x, uint32_t function, uint32_t returnAddress) {
  ctx::callAt(x, function, offsetOf(returnAddress));
}
/** Store exactly one guest word at a named module-relative global. */
void storeWord(SwapCtx &x, uint32_t offset, uint32_t value) {
  x.at<uint32_t>(x.addr(offset)) = value;
}
/** Commit the native flag-setting exit with its r3/r4/r5 residues. */
void finishFlag(SwapCtx &x, uint32_t offset, uint32_t bit) {
  x.c->r[5] = x.at<uint8_t>(x.addr(offset));
  x.c->r[4] = x.c->r[5] | bit;
  x.at<uint8_t>(x.addr(offset)) = uint8_t(x.c->r[4]);
  x.c->r[3] = ctx::upperAddress(x, offset);
  x.ret(1);
}
/** Set a flag before a later call/copy; retain the different native residues.
 */
void flagBeforeCall(SwapCtx &x, uint32_t offset, uint32_t bit) {
  x.c->r[4] = x.at<uint8_t>(x.addr(offset));
  x.c->r[3] = x.c->r[4] | bit;
  x.at<uint8_t>(x.addr(offset)) = uint8_t(x.c->r[3]);
  x.c->r[2] = ctx::upperAddress(x, offset);
}
/** Native no-op commands retain all residuals except their result1. */
void success(SwapCtx &x) { x.ret(1); }
/** Completion marker is independent of the receive-frame phase. */
void markDone(SwapCtx &x) {
  x.c->r[3] = 1;
  storeWord(x, kDone, 1);
  x.ret(0);
}
/** Unknown/4/5 reply path, preserving incoming r2/r3 at the native boundary. */
void rejectCommand(SwapCtx &x) {
  x.c->r[4] = 1;
  x.c->r[5] = x.c->r[6] = x.c->r[7] = 0;
  invoke(x, fn::Reply, 0x09F5BC48);
  markDone(x);
}
/** Command2 starts protocol bit0, publishes status3 with residual r5, then
 * reads the fresh full side/mode. It invokes the native reset only for mode
 * zero. */
void beginProtocol(SwapCtx &x) {
  flagBeforeCall(x, kFlags, 1);
  x.c->r[4] = 3;
  x.c->r[6] = x.c->r[7] = 0;
  invoke(x, fn::Reply, 0x09F5B404);
  x.c->r[3] = ctx::word(x, kSide) << 2;
  x.c->r[2] = x.at<uint32_t>(x.addr(kModes) + x.c->r[3]);
  if (!x.c->r[2])
    invoke(x, fn::Reset45BC0, 0x09F5B430);
  x.ret(1);
}
void flag01(SwapCtx &x) { finishFlag(x, kFlags, 1); }
void flag02(SwapCtx &x) { finishFlag(x, kFlags, 2); }
void flag08(SwapCtx &x) { finishFlag(x, kFlags, 8); }
void flag20(SwapCtx &x) { finishFlag(x, kFlags, 32); }
/** Copy the full28-byte staged action before optional native finalization. */
void copyAction(SwapCtx &x, bool finalize) {
  x.c->r[4] = x.addr(kAction);
  x.c->r[5] = x.addr(kPayload);
  x.c->r[6] = 28;
  invoke(x, fn::Copy, finalize ? 0x09F5B47C : 0x09F5B4A4);
  if (finalize)
    invoke(x, fn::FinalizeAction, 0x09F5B484);
  x.ret(1);
}
void actionAndFinalize(SwapCtx &x) { copyAction(x, true); }
void actionOnly(SwapCtx &x) { copyAction(x, false); }
/** Decode little-endian notification payload without unaligned word loads. */
void publishNotification(SwapCtx &x) {
  x.c->r[5] = half(x, 1);
  x.c->r[3] = half(x, 2);
  x.c->r[4] = half(x, 0);
  x.c->r[2] = x.c->r[3] << 16;
  x.c->r[5] |= x.c->r[2];
  invoke(x, fn::PublishNotification, 0x09F5B4F8);
  x.ret(1);
}
/** Mode selector0/1/2 invokes its native operation; other values are ignored.
 */
void dispatchMode(SwapCtx &x) {
  x.c->r[2] = ctx::upperAddress(x, kStaging);
  x.c->r[3] = half(x, 0);
  if (!x.c->r[3])
    invoke(x, fn::Mode0, 0x09F5B558);
  else if (x.c->r[3] == 2) {
    x.c->r[2] = 2;
    invoke(x, fn::Mode2, 0x09F5B548);
  } else if (x.c->r[3] == 1) {
    x.c->r[2] = 1;
    invoke(x, fn::Mode1, 0x09F5B538);
  }
  x.ret(1);
}
/** Replace the pending notification list. The code byte is stored before the
 * row's high payload halfword is read, matching native live memory order.
 * No capacity/length guard is invented; callers must supply readable rows. */
void receiveNotifications(SwapCtx &x) {
  x.c->r[6] = half(x, 0);
  storeWord(x, kPendingCount, x.c->r[6]);
  x.c->r[7] = x.addr(kPayload) + 2;
  x.c->r[5] = x.addr(kCommon);
  x.c->r[8] = 0;
  while (x.c->r[8] < x.c->r[6]) {
    const auto row = x.c->r[7];
    const auto code = x.at<NotificationWireRow>(row).code;
    x.c->r[4] = x.at<NotificationWireRow>(row).low;
    x.at<uint8_t>(x.addr(kCodes) + x.c->r[8]) = uint8_t(code);
    x.c->r[3] = uint32_t(x.at<NotificationWireRow>(row).high) << 16;
    x.c->r[3] |= x.c->r[4];
    x.c->r[2] = x.addr(kPayloads) + x.c->r[8] * 4;
    x.at<uint32_t>(x.c->r[2]) = x.c->r[3];
    x.c->r[7] += sizeof(NotificationWireRow);
    ++x.c->r[8];
  }
  x.ret(1);
}
void resetAndReceiveNotifications(SwapCtx &x) {
  storeWord(x, kFrameIndex, 0);
  storeWord(x, kUnknownD070, 0);
  storeWord(x, kUnknownD074, 0);
  flagBeforeCall(x, kFlags, 16);
  receiveNotifications(x);
}
/** Commands0E/11 preserve a raw side XOR1 routing word and delegate all three
 * staged halfwords to the same native operation, with distinct return sites. */
void receiveTriple(SwapCtx &x, uint32_t returnAddress) {
  x.c->r[3] = ctx::word(x, kSide) ^ 1u;
  x.c->r[4] = half(x, 0);
  x.c->r[5] = half(x, 1);
  x.c->r[6] = half(x, 2);
  x.c->r[2] = ctx::upperAddress(x, kUnknownCD8);
  storeWord(x, kUnknownCD8, x.c->r[3]);
  x.c->r[7] = 3;
  invoke(x, fn::Operation314B8, returnAddress);
  storeWord(x, kUnknownD068, 1);
  finishFlag(x, kFlags, 32);
}
void triple0E(SwapCtx &x) { receiveTriple(x, 0x09F5B65C); }
void triple11(SwapCtx &x) { receiveTriple(x, 0x09F5B7CC); }
void resetFrameSelection(SwapCtx &x) {
  x.c->r[4] = half(x, 0);
  storeWord(x, kFrameIndex, x.c->r[4]);
  storeWord(x, kUnknownD070, 0);
  storeWord(x, kUnknownD074, 1);
  finishFlag(x, kFlags, 16);
}
void selectFrame(SwapCtx &x) {
  x.c->r[4] = half(x, 0);
  storeWord(x, kFrameIndex, x.c->r[4]);
  x.c->r[3] = ctx::upperAddress(x, kFrameIndex);
  x.ret(1);
}
/** Copy24 bytes to the staged index. Some commands additionally publish that
 * index and use a base-address r3 residue; command12 uses the index*24 residue.
 */
void copyIndexedFrame(SwapCtx &x, uint32_t returnAddress, bool publishIndex) {
  const auto index = half(x, 0);
  x.c->r[4] = index;
  if (publishIndex)
    storeWord(x, kFrameIndex, index);
  x.c->r[3] = publishIndex ? x.addr(kCommon) : index * kFrameBytes;
  x.c->r[2] = x.addr(kCommon) + index * kFrameBytes;
  x.c->r[4] = frameAddress(x, index);
  x.c->r[5] = x.addr(kPayload) + 2;
  x.c->r[6] = kFrameBytes;
  invoke(x, fn::Copy, returnAddress);
}
void indexedFrameOnly(SwapCtx &x) {
  copyIndexedFrame(x, 0x09F5B6C0, false);
  x.ret(1);
}
/** Acknowledgement variants clear their own protocol byte after copying. */
void indexedFrameFlag(SwapCtx &x, uint32_t returnAddress, uint32_t byte,
                      uint32_t bit) {
  copyIndexedFrame(x, returnAddress, true);
  x.at<uint8_t>(x.addr(kFlags) + byte) = 0;
  finishFlag(x, kFlags1, bit);
}
void indexedFrame1A(SwapCtx &x) {
  indexedFrameFlag(x, 0x09F5B970, kProtocol1AByte, 4);
}
void indexedFrame1C(SwapCtx &x) {
  indexedFrameFlag(x, 0x09F5B8A8, kProtocol1CByte, 16);
}
/** These variants set the acknowledgement before the copy, and reload the
 * current full frame-index word rather than taking an index from the payload.
 */
void copyCurrentFrame(SwapCtx &x, uint32_t bit, uint32_t returnAddress) {
  flagBeforeCall(x, kFlags1, bit);
  const auto index = ctx::word(x, kFrameIndex);
  x.c->r[3] = index * kFrameBytes;
  x.c->r[2] = x.addr(kCommon) + x.c->r[3];
  x.c->r[4] = frameAddress(x, index);
  x.c->r[5] = x.addr(kPayload);
  x.c->r[6] = kFrameBytes;
  invoke(x, fn::Copy, returnAddress);
  x.ret(1);
}
void currentFrame1B(SwapCtx &x) { copyCurrentFrame(x, 8, 0x09F5B9F4); }
void currentFrame1D(SwapCtx &x) { copyCurrentFrame(x, 32, 0x09F5B92C); }
/** Six halfwords encode two full words and two scalar arguments. */
void receiveSixHalfwords(SwapCtx &x) {
  x.c->r[4] = half(x, 0);
  x.c->r[5] = half(x, 1) | (uint32_t(half(x, 2)) << 16);
  x.c->r[3] = half(x, 4);
  x.c->r[2] = x.c->r[3] << 16;
  x.c->r[7] = half(x, 3) | x.c->r[2];
  x.c->r[6] = half(x, 5);
  invoke(x, fn::Operation49BB0, 0x09F5B724);
  x.ret(1);
}
void receiveBlock16(SwapCtx &x) {
  x.c->r[4] = x.addr(kUnknownD1C);
  x.c->r[5] = x.addr(kPayload);
  x.c->r[6] = 16;
  invoke(x, fn::Copy, 0x09F5B844);
  finishFlag(x, kFlags1, 2);
}
void receiveOperation1E(SwapCtx &x) {
  x.c->r[5] = half(x, 0);
  x.c->r[6] = x.addr(kPayload) + 2;
  x.c->r[4] = ctx::word(x, kSide);
  x.c->r[2] = ctx::upperAddress(x, kSide);
  x.c->r[7] = 8;
  invoke(x, fn::Operation2DC28, 0x09F5B81C);
  storeWord(x, kUnknownCF8, 1);
  x.c->r[3] = ctx::upperAddress(x, kUnknownCF8);
  x.ret(1);
}
/** Enqueue a four-halfword action without rewriting its opcode or owner bits.
 */
void enqueueAction(SwapCtx &x) {
  x.c->r[4] = half(x, 0);
  x.c->r[5] = half(x, 1);
  x.c->r[6] = half(x, 2);
  x.c->r[7] = half(x, 3);
  x.c->r[2] = ctx::upperAddress(x, kStaging);
  invoke(x, fn::EnqueueAction, 0x09F5BBF0);
  x.ret(1);
}
/** Native preparation may mark physical-key metadata before resolver setup.
 * Reload context after the card predicate; bit1 skips both predicate and setup.
 * Do not turn admission failure into rollback of earlier copy/metadata effects.
 */
void prepareFrame(SwapCtx &x) {
  const auto index = half(x, 0);
  storeWord(x, kFrameIndex, index);
  x.c->r[3] = x.addr(kCommon);
  x.c->r[2] = x.addr(kCommon) + index * kFrameBytes;
  x.c->r[16] = frameAddress(x, index);
  x.c->r[4] = x.c->r[16];
  x.c->r[5] = x.addr(kPayload) + 2;
  x.c->r[6] = kFrameBytes;
  invoke(x, fn::Copy, 0x09F5BA3C);
  x.c->r[2] = (x.at<uint8_t>(x.c->r[16] + kSerialFieldOffset) >> 1) & 1u;
  if (!x.c->r[2]) {
    x.c->r[4] = x.at<uint16_t>(x.c->r[16]);
    invoke(x, fn::CardPredicate, 0x09F5BA58);
    if (!x.c->r[2]) {
      x.c->r[4] = ctx::word(x, kSide);
      x.c->r[3] = ctx::owner(x, x.c->r[16]);
      x.c->r[2] = x.c->r[3] ^ ((ctx::sourceHigh(x, x.c->r[16]) >> 6) & 1u);
      if (x.c->r[4] == x.c->r[2]) {
        const auto key =
            (x.at<uint16_t>(x.c->r[16] + kSerialFieldOffset) >> 6) & 511u;
        x.c->r[5] = descriptorPlayerRecord(x, 0) + key * 4;
        x.c->r[4] = x.at<uint8_t>(x.c->r[5] + kMetadataByteOffset);
        x.c->r[3] = 128;
        x.c->r[2] = x.c->r[4] | 128u;
        x.at<uint8_t>(x.c->r[5] + kMetadataByteOffset) = uint8_t(x.c->r[2]);
      }
    }
    x.c->r[2] = ctx::upperAddress(x, kFrameIndex);
    x.c->r[5] = ctx::word(x, kFrameIndex);
    x.c->r[4] = x.c->r[16];
    invoke(x, fn::Setup, 0x09F5BACC);
  }
  x.c->r[4] = x.c->r[16];
  invoke(x, fn::Admission, 0x09F5BAD8);
  if (!x.c->r[2]) {
    x.c->r[4] = 25;
    x.c->r[5] = x.c->r[6] = x.c->r[7] = 0;
    invoke(x, fn::Reply, 0x09F5BAF4);
    x.ret(1);
    return;
  }
  x.at<uint8_t>(x.addr(kFlags) + kProtocol18Byte) = 0;
  finishFlag(x, kFlags1, 64);
}
/** Command19 always clears phase, then uses unsigned read-length>=24 and the
 * signed full active count. The source's24/48-byte copy is count-derived and
 * independent of the sender index. No extra length/topology guard is added. */
void completeFrames(SwapCtx &x) {
  x.c->r[3] = ctx::upperAddress(x, kPhase);
  x.c->r[1] = x.c->r[2] < 24;
  storeWord(x, kPhase, 0);
  if (x.c->r[1]) {
    x.ret(1);
    return;
  }
  x.c->r[2] = ctx::word(x, kFrameCount);
  x.c->r[1] = ctx::signedValue(x.c->r[2]) < 2;
  const auto relative = x.c->r[2] - (x.c->r[1] ? 1u : 2u);
  x.c->r[3] = relative * kFrameBytes;
  x.c->r[2] = x.addr(kCommon) + x.c->r[3];
  x.c->r[4] = frameAddress(x, relative);
  x.c->r[5] = x.addr(kPayload);
  x.c->r[6] = x.c->r[1] ? 24 : 48;
  invoke(x, fn::Copy, x.c->r[1] ? 0x09F5BBB8 : 0x09F5BB84);
  x.ret(1);
}
using Handler = void (*)(SwapCtx &);
constexpr std::array<Handler, 32> kHandlers{success,
                                            markDone,
                                            beginProtocol,
                                            flag01,
                                            rejectCommand,
                                            rejectCommand,
                                            success,
                                            enqueueAction,
                                            flag08,
                                            publishNotification,
                                            dispatchMode,
                                            receiveNotifications,
                                            resetAndReceiveNotifications,
                                            flag20,
                                            triple0E,
                                            resetFrameSelection,
                                            flag20,
                                            triple11,
                                            indexedFrameOnly,
                                            selectFrame,
                                            receiveSixHalfwords,
                                            actionAndFinalize,
                                            actionOnly,
                                            flag02,
                                            prepareFrame,
                                            completeFrames,
                                            indexedFrame1A,
                                            currentFrame1B,
                                            indexedFrame1C,
                                            currentFrame1D,
                                            receiveOperation1E,
                                            receiveBlock16};
/** Receive and dispatch one deferred envelope, preserving all native fallback
 * decisions. A blocked protocol returns1 before receiving. Zero receive polls
 * readiness/completion; nonzero receive is accounted, then its command is read
 * again. The immutable32-entry EU table selects focused handlers. Internal
 * generated entry labels remain available and are not registered as extra
 * swaps. Received length is a native residue, not a cached/reinterpreted
 * Boolean. */
void receiveAndDispatchDeferredCommand(SwapCtx &x) {
  CallbackFrame<1> frame(x);
  x.c->r[2] = x.at<uint8_t>(x.addr(kFlags)) & 1u;
  if (x.c->r[2]) {
    x.ret(1);
    return;
  }
  x.c->r[2] = ctx::upperAddress(x, kStaging);
  x.at<uint16_t>(x.addr(kStaging)) = 0;
  x.c->r[4] = x.addr(kStaging);
  invoke(x, fn::Receive, 0x09F5B354);
  if (!x.c->r[2]) {
    invoke(x, fn::Ready, 0x09F5B364);
    if (x.c->r[2]) {
      invoke(x, fn::PollDone, 0x09F5B374);
      if (!x.c->r[2]) {
        x.ret(1);
        return;
      }
    }
    markDone(x);
    return;
  }
  x.c->r[3] = ctx::upperAddress(x, kStaging);
  x.c->r[4] = x.at<uint16_t>(x.addr(kStaging));
  x.c->r[5] = 0;
  invoke(x, fn::Account, 0x09F5B39C);
  const auto command = x.at<uint16_t>(x.addr(kStaging));
  x.c->r[3] = command;
  x.c->r[1] = command < kHandlers.size();
  if (!x.c->r[1]) {
    rejectCommand(x);
    return;
  }
  x.c->r[4] = x.addr(kTable);
  // Each handler receives its original table-target scratch residue. These
  // verified offsets are code labels, not additional swappable functions.
  constexpr std::array<uint32_t, 32> kEntries{
      0xEFBCC, 0xF0420, 0xEFBD4, 0xEFC3C, 0xF0434, 0xF0434, 0xF03C4, 0xF03CC,
      0xF03F8, 0xEFCD4, 0xEFD00, 0xEFD9C, 0xEFD64, 0xEFE04, 0xEFE2C, 0xEFF2C,
      0xEFF74, 0xEFF9C, 0xEFE8C, 0xEFEC8, 0xEFEE0, 0xEFC64, 0xEFC8C, 0xEFCAC,
      0xF01FC, 0xF0328, 0xF0134, 0xF01A0, 0xF006C, 0xF00D8, 0xEFFFC, 0xF002C};
  x.c->r[3] = x.addr(kEntries[command]);
  kHandlers[command](x);
}
SwapReg reg({"libduel_eng.ReceiveAndDispatchDeferredCommand", "libduel_eng",
             offsetOf(0x09F5B31C), receiveAndDispatchDeferredCommand});
} // namespace
