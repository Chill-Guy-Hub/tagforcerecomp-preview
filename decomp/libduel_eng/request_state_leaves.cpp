/* EU small functions over the request record and the duel request-state block.
 * See docs/tf1effects/REQUEST_STATE_LEAVES.md. */
#include "callback_frame.h"
#include "duel_data.h"
#include "native_call.h"

namespace {
using namespace duel_eng;
namespace fn {
// Next native step after a request is stored; its purpose is not established.
constexpr uint32_t ContinueRequest = offsetOf(0x09E99344);
constexpr uint32_t CommitRequestState = offsetOf(0x09E91FA0);
constexpr uint32_t UpdateRequestFlags = offsetOf(0x09E9B0B0);
constexpr uint32_t ApplyRequestRange = offsetOf(0x09E8D03C);
} // namespace fn

/** Global request record written by the recorder wrappers (selector requests). */
struct RequestRecord {
    uint32_t argument;    // +0x00, first recorder argument
    uint32_t selector;    // +0x04
    uint32_t unknown08;
    uint16_t halfword0;   // +0x0C
    uint16_t halfword1;   // +0x0E
};
static_assert(sizeof(RequestRecord) == 0x10);
constexpr uint32_t kRequestRecord = 0x09F7D500;

/** Block of duel request state; only some fields are touched here. */
struct RequestState {
    uint32_t unknown00;  // 09F7D4BC
    uint32_t unknown04;  // 09F7D4C0
    uint32_t unknown08;
    uint32_t unknown0C;  // 09F7D4C8
    uint32_t unknown10;  // 09F7D4CC
    uint32_t unknown14;  // 09F7D4D0
    uint32_t unknown18;
    uint32_t unknown1C;  // 09F7D4D8
    uint32_t unknown20;  // 09F7D4DC
    uint32_t unknown24;  // 09F7D4E0
    uint32_t unknown28;  // 09F7D4E4
    uint32_t unknown2C;
    uint32_t unknown30;
    uint32_t unknown34;  // 09F7D4F0
};
static_assert(sizeof(RequestState) == 0x38);
constexpr uint32_t kRequestState = 0x09F7D4BC;
constexpr uint32_t kPhaseWord = 0x09F77884; // copied into the state by two resets

constexpr uint32_t kSelectorWithSide = 9;
constexpr uint32_t kFlagSet = 1, kStateThirteen = 13;
constexpr uint32_t kRecordMatch = 11, kRecordMismatchResult = 2048;

namespace site {
constexpr uint32_t CommitA = 0x09E9D038, CommitB = 0x09E9D070;
constexpr uint32_t UpdateFlags = 0x09E9B210, ApplyRange = 0x09E9B4A4;
} // namespace site

RequestRecord &record(SwapCtx &x) { return x.at<RequestRecord>(x.moved(kRequestRecord, kModuleBase)); }
RequestState &state(SwapCtx &x) { return x.at<RequestState>(x.moved(kRequestState, kModuleBase)); }
uint32_t upper(SwapCtx &x, uint32_t address) { return next_callbacks::upperAddress(x, offsetOf(address)); }

/** Stores the four recorder arguments and continues with the next native step;
 * its result and registers are the function's own. */
void storeRequestRecord(SwapCtx &x) {
    RequestRecord &r = record(x);
    x.c->r[2] = upper(x, kRequestRecord);
    r.argument = x.arg(0);
    r.selector = x.arg(1);
    r.halfword0 = static_cast<uint16_t>(x.arg(2));
    r.halfword1 = static_cast<uint16_t>(x.arg(3));
    x.ret(contextCall(x, fn::ContinueRequest, x.arg(0), x.arg(1), x.arg(2), x.arg(3)));
}

/** Common tail of the two request resets: state words 2 and 3 cleared, and the
 * phase word copied to the last word. */
void finishReset(SwapCtx &x) {
    RequestState &s = state(x);
    s.unknown10 = 0;
    s.unknown0C = 0;
    const uint32_t phase = x.at<uint32_t>(x.moved(kPhaseWord, kModuleBase));
    s.unknown1C = phase;
    x.c->r[3] = upper(x, kRequestState);
    x.c->r[4] = phase;
}
/** Reset with state word 0 = argument 0 and word 0x34 cleared. */
void resetWithArgument(SwapCtx &x) {
    RequestState &s = state(x);
    x.c->r[3] = upper(x, kRequestState);
    s.unknown04 = x.arg(0);
    s.unknown34 = 0;
    finishReset(x);
}
/** Reset with state word 0 = 9 and word 0x34 = argument 0. */
void resetWithSelectorNine(SwapCtx &x) {
    RequestState &s = state(x);
    x.c->r[5] = kSelectorWithSide;
    s.unknown04 = kSelectorWithSide;
    s.unknown34 = x.arg(0);
    finishReset(x);
}
/** Clears word 0 and installs the flag and state 13, only when word 0 was set. */
void armStateThirteen(SwapCtx &x) {
    RequestState &s = state(x);
    const uint32_t previous = s.unknown04;
    x.c->r[3] = previous;
    if (!previous)
        return;
    s.unknown04 = 0;
    s.unknown0C = kFlagSet;
    s.unknown14 = kStateThirteen;
    x.c->r[4] = kStateThirteen;
    x.c->r[3] = upper(x, kRequestState);
}

/** (arg0 -> word 0x20, arg2 -> word 0), then the shared commit with (1, 1, 0);
 * returns 1. Two functions share the body and differ in the return site. */
void commitRequestState(SwapCtx &x, uint32_t returnSite) {
    CallbackFrame<0> frame(x);
    RequestState &s = state(x);
    x.c->r[2] = upper(x, kRequestState);
    s.unknown20 = x.arg(0);
    s.unknown00 = x.arg(2);
    x.c->r[4] = 1;
    x.c->r[5] = 1;
    x.c->r[6] = 0;
    next_callbacks::callAt(x, fn::CommitRequestState, offsetOf(returnSite));
    x.ret(1);
}

void commitRequestStateA(SwapCtx &x) { commitRequestState(x, site::CommitA); }
void commitRequestStateB(SwapCtx &x) { commitRequestState(x, site::CommitB); }

/** Runs the shared flag update and returns zero. */
void updateFlagsReturnZero(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    next_callbacks::callAt(x, fn::UpdateRequestFlags, offsetOf(site::UpdateFlags));
    x.ret(0);
}

/** Applies the range word pair: (word 0x20, word 0x24 + word 0x28) to the shared
 * step, then clears word 0x0C. */
void applyRequestRange(SwapCtx &x) {
    CallbackFrame<0> frame(x);
    RequestState &s = state(x);
    x.c->r[2] = upper(x, kRequestState);
    x.c->r[5] = s.unknown24 + s.unknown28;
    x.c->r[3] = s.unknown28;
    x.c->r[4] = s.unknown20;
    next_callbacks::callAt(x, fn::ApplyRequestRange, offsetOf(site::ApplyRange));
    x.c->r[3] = upper(x, kRequestState);
    s.unknown0C = 0;
}

/** Returns 2048 when argument 0 differs from the record's first word and
 * argument 1 is 11, else 0. */
void recordMismatchAtEleven(SwapCtx &x) {
    const uint32_t first = record(x).argument;
    x.c->r[2] = first;
    x.ret(x.arg(0) != first && x.arg(1) == kRecordMatch ? kRecordMismatchResult : 0);
}

/** Returns 2048 when argument 0 equals bit 0 of byte 2 of the context object
 * behind the optional pointer, and argument 1 is 11; otherwise 0. */
void contextOwnerMatchAtEleven(SwapCtx &x) {
    const uint32_t object = x.at<uint32_t>(x.moved(kDuel47DCValuePointer, kModuleBase));
    const uint32_t owner = x.at<uint8_t>(object + 2) & 1;
    x.c->r[2] = owner;
    x.ret(x.arg(0) == owner && x.arg(1) == kRecordMatch ? kRecordMismatchResult : 0);
}

// clang-format off
SwapReg rStore({"libduel_eng.StoreRequestRecord","libduel_eng",offsetOf(0x09E99404),storeRequestRecord});
SwapReg rResetA({"libduel_eng.ResetRequestStateWithArgument","libduel_eng",offsetOf(0x09E9C6C8),resetWithArgument});
SwapReg rResetB({"libduel_eng.ResetRequestStateForSelectorNine","libduel_eng",offsetOf(0x09E9C734),resetWithSelectorNine});
SwapReg rArm({"libduel_eng.ArmRequestStateThirteen","libduel_eng",offsetOf(0x09E9CDC0),armStateThirteen});
SwapReg rCommitA({"libduel_eng.CommitRequestStateA","libduel_eng",offsetOf(0x09E9D010),commitRequestStateA});
SwapReg rCommitB({"libduel_eng.CommitRequestStateB","libduel_eng",offsetOf(0x09E9D048),commitRequestStateB});
SwapReg rFlags({"libduel_eng.UpdateRequestFlagsReturnZero","libduel_eng",offsetOf(0x09E9B200),updateFlagsReturnZero});
SwapReg rRange({"libduel_eng.ApplyRequestRange","libduel_eng",offsetOf(0x09E9B47C),applyRequestRange});
SwapReg rMismatch({"libduel_eng.RecordMismatchAtEleven","libduel_eng",offsetOf(0x09E9A2A4),recordMismatchAtEleven});
SwapReg rOwner({"libduel_eng.ContextOwnerMatchAtEleven","libduel_eng",offsetOf(0x09EE7D08),contextOwnerMatchAtEleven});
// clang-format on
} // namespace
