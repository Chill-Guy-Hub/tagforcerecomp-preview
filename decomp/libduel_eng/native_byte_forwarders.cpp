/* EU native byte forwarding and published-argument callback boundary. */
#include "callback_frame.h"
#include "next_callbacks.h"
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
constexpr uint32_t MemSetImport = 0xFA278;
constexpr uint32_t MemCopyImport = 0xFA288;
} // namespace fn
struct PublishedArguments {
  uint32_t callback;
  uint32_t arguments[4];
};
static_assert(sizeof(PublishedArguments) == 20 &&
              offsetof(PublishedArguments, arguments) == 4);
constexpr uint32_t kPublishedArguments = 0x112810;
/** Publish all four incoming argument words, then call the currently stored
 * guest callback. Read its address after the stores: it is not an immutable
 * host function pointer. Forward remaining argument registers unchanged and
 * expose the loaded pointer in r2, plus the exact 16-byte guest frame/return
 * site. The callback may mutate the published arguments or its own address;
 * retain those changes and all volatile-register effects, but replace its
 * return word with 1. Restore ra from guest memory. There is no null check,
 * result-based failure path, private queue or ownership inference. */
void publishArgumentsAndInvokeCallback(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  auto &published = x.at<PublishedArguments>(x.addr(kPublishedArguments));
  for (unsigned j = 0; j < 4; ++j)
    published.arguments[j] = x.arg(j);
  x.ret(published.callback);
  const auto callback = x.c->r[2];
  x.c->r[31] = x.addr(offsetOf(0x09F62DC0));
  x.callAddr(callback, x.arg(0), x.arg(1), x.arg(2), x.arg(3), x.arg(4),
             x.arg(5), x.arg(6), x.arg(7));
  x.ret(1);
}
/** Tail-forward (destination, length) to native memset(destination, 0, length).
 * No guest frame is reserved and the incoming ra/r2 and residual registers
 * reach the import unchanged except for the two argument moves. In particular
 * do not replace the import's result or add pointer/size checks. */
void clearBytesThroughNative(SwapCtx &x) {
  x.c->r[6] = x.arg(1);
  x.c->r[5] = 0;
  ctx::call(x, fn::MemSetImport);
}
/** Tail-forward all registers to the native memcpy import. This real EU start
 * is a distinct callable wrapper, not an alias registration or an additional
 * implementation of memcpy. Native return value, clobbers and memory effects
 * pass through unchanged; no guest stack frame or synthetic return site. */
void copyBytesThroughNative(SwapCtx &x) { ctx::call(x, fn::MemCopyImport); }
SwapReg publish({"libduel_eng.PublishArgumentsAndInvokeCallback", "libduel_eng",
                 offsetOf(0x09F62D88), publishArgumentsAndInvokeCallback});
SwapReg clear({"libduel_eng.ClearBytesThroughNative", "libduel_eng",
               offsetOf(0x09F62E44), clearBytesThroughNative});
SwapReg copy({"libduel_eng.CopyBytesThroughNative", "libduel_eng",
              offsetOf(0x09F62E50), copyBytesThroughNative});
} // namespace
