/* EU wrappers that pack a command header and up to three halfwords and jump to
 * the native action-packet queue. See docs/tf1effects/PACKET_AND_COMMAND_WRAPPERS.md. */
#include "effect_context.h"

namespace {
using namespace duel_eng;
namespace fn {
// Admission of one four-halfword packet (EnqueueNativeActionPacket).
constexpr uint32_t EnqueuePacket = offsetOf(0x09F38F00);
// Neighbouring entry the argument-less wrapper forwards to unchanged.
constexpr uint32_t PacketEndpoint = offsetOf(0x09F38FD8);
} // namespace fn

// Command numbers are protocol values; no gameplay meaning is attached.
enum class Command : uint16_t {
    Protocol29 = 0x29,
    Protocol2F = 0x2F,
    Protocol33 = 0x33,
    Protocol3A = 0x3A,
    Protocol3F = 0x3F,
};
constexpr uint32_t kOwnerFlag = 0x8000, kHalfMask = 0xFFFF;

/** Header from the full owner word: any nonzero value sets bit 15. The wrapper
 * also leaves the unmasked header in r2. */
uint32_t header(SwapCtx &x, Command command, uint32_t owner) {
    const uint32_t word = static_cast<uint32_t>(command) | (owner ? kOwnerFlag : 0);
    x.c->r[2] = word;
    return word;
}
/** Tail call: the queue's result and registers are the wrapper's own. */
void tailEnqueue(SwapCtx &x, uint32_t command, uint32_t h1, uint32_t h2, uint32_t h3) {
    x.ret(contextCall(x, fn::EnqueuePacket, command & kHalfMask, h1, h2, h3));
}

/** Command 0x2F: halfword 1 = argument 1, constants 1 and 0 after it. */
void enqueueCommand2F(SwapCtx &x) {
    tailEnqueue(x, header(x, Command::Protocol2F, x.arg(0)), x.arg(1) & kHalfMask, 1, 0);
}
/** Command 0x33: constant 13, then argument 2 and argument 1 as halfwords. */
void enqueueCommand33(SwapCtx &x) {
    const uint32_t h = header(x, Command::Protocol33, x.arg(0));
    tailEnqueue(x, h, 13, x.arg(2) & kHalfMask, x.arg(1) & kHalfMask);
}
/** Command 0x29 with argument 1 only; two entry points share this body. */
void enqueueCommand29(SwapCtx &x) {
    tailEnqueue(x, header(x, Command::Protocol29, x.arg(0)), x.arg(1) & kHalfMask, 0, 0);
}
/** Command 0x3A: argument 1 low byte with bit 8 set, then the low and high
 * halves of argument 2; r2 keeps the low half of argument 2. */
void enqueueCommand3A(SwapCtx &x) {
    const uint32_t h = header(x, Command::Protocol3A, x.arg(0));
    const uint32_t low = x.arg(2) & kHalfMask, high = (x.arg(2) >> 16) & kHalfMask;
    x.c->r[2] = low;
    tailEnqueue(x, h, (x.arg(1) & 0xFF) | 0x100, low, high);
}
/** Command 0x3F: a halfword built from a ten-bit value of argument 1 and the
 * low bit of argument 0, then a second halfword from the same bit. r2 keeps the
 * second halfword's unmasked value and r3 the shifted ten-bit field. */
void enqueueCommand3F(SwapCtx &x) {
    const uint32_t bit = x.arg(0) & 1, field = (x.arg(1) & 0x3FF) << 6;
    x.c->r[3] = field;
    x.c->r[2] = bit | 0x5C;
    tailEnqueue(x, 0x3F, (field | bit | 0x1E) & kHalfMask, (bit | 0x5C) & kHalfMask, 0);
}
/** Unchanged forwards: arguments and registers are the queue's own. */
void forwardToEnqueue(SwapCtx &x) {
    x.ret(x.callLocal(fn::EnqueuePacket, x.arg(0), x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7)));
}
void forwardToEndpoint(SwapCtx &x) {
    x.ret(x.callLocal(fn::PacketEndpoint, x.arg(0), x.arg(1), x.arg(2), x.arg(3), x.arg(4), x.arg(5), x.arg(6), x.arg(7)));
}

// clang-format off
SwapReg r2F({"libduel_eng.EnqueueCommand2F","libduel_eng",offsetOf(0x09F28A68),enqueueCommand2F});
SwapReg r33({"libduel_eng.EnqueueCommand33","libduel_eng",offsetOf(0x09F2AF2C),enqueueCommand33});
SwapReg r3F({"libduel_eng.EnqueueCommand3F","libduel_eng",offsetOf(0x09F2F984),enqueueCommand3F});
SwapReg r29a({"libduel_eng.EnqueueCommand29A","libduel_eng",offsetOf(0x09F2FDF0),enqueueCommand29});
SwapReg r29b({"libduel_eng.EnqueueCommand29B","libduel_eng",offsetOf(0x09F2FE14),enqueueCommand29});
SwapReg r3A({"libduel_eng.EnqueueCommand3A","libduel_eng",offsetOf(0x09F3068C),enqueueCommand3A});
SwapReg rFwdQueue({"libduel_eng.ForwardToEnqueuePacket","libduel_eng",offsetOf(0x09F622B4),forwardToEnqueue});
SwapReg rFwdEndpoint({"libduel_eng.ForwardToPacketEndpoint","libduel_eng",offsetOf(0x09F622BC),forwardToEndpoint});
// clang-format on
} // namespace
