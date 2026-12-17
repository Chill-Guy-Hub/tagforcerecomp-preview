/* EU action dispatcher. Numeric consumer names preserve verified command IDs.
 */
#include "callback_frame.h"
#include "native_call.h"
#include <array>
namespace {
using namespace duel_eng;
namespace ctx = duel_eng::next_callbacks;
namespace fn {
// Values are module-relative function starts, not host addresses or aliases.
enum class Consumer : uint32_t {
  Command01 = 0xD583C,
  Command02 = 0xD5B1C,
  Command03 = 0xD5B54,
  Command04 = 0xD5974,
  Command05 = 0xD58A4,
  Command06 = 0xD61FC,
  Command07 = 0xD6380,
  Command08 = 0xD648C,
  Command09 = 0xD5CCC,
  Command0A = 0xD5C98,
  Command0B = 0xD64FC,
  Command0C = 0xD5AEC,
  Command0D = 0xD5AF4,
  Command0E = 0xD5AFC,
  Command0F = 0xD5B04,
  Command10 = 0xD5B0C,
  Command11 = 0xD5B14,
  Command12 = 0xD5F60,
  Command13 = 0xD5FF4,
  Command14 = 0xD5E68,
  Command15 = 0xCE2D4,
  Command16 = 0xCEC70,
  Command17 = 0xCE840,
  Command18 = 0xCE900,
  Command19 = 0xCE324,
  Command1A = 0xCE6A4,
  Command1B = 0xCEAFC,
  Command1C = 0xCEC9C,
  Command1D = 0xCED80,
  Command1E = 0xCEDC8,
  Command1F = 0xCEE44,
  Command20 = 0xCEE7C,
  Command21 = 0xCEF30,
  Command22 = 0xD5D50,
  Command23 = 0xCCDC4,
  Command24 = 0xCD500,
  Command25 = 0xCD508,
  Command26 = 0xCD510,
  Command27 = 0xCD678,
  Command28 = 0xD1BB8,
  Command29 = 0xD1D80,
  Command2A = 0xD5E0C,
  Command2B = 0xD6580,
  Command2C = 0xCC240,
  Command2D = 0xCC428,
  Command2E = 0xD3D78,
  Command2F = 0xD4058,
  Command30 = 0xD4148,
  Command31 = 0xD203C,
  Command32 = 0xD28F4,
  Command33 = 0xD3710,
  Command34 = 0xD0E88,
  Command35 = 0xD11FC,
  Command36 = 0xD1568,
  Command37 = 0xD1660,
  Command38 = 0xD15FC,
  Command39 = 0xD1794,
  Command3A = 0xD183C,
  Command3B = 0xD466C,
  Command3C = 0xD1914,
  Command3D = 0xD05EC,
  Command3E = 0xD09D8,
  Command3F = 0xCF23C,
  Command40 = 0xCF91C,
  Command41 = 0xD0138,
  Command42 = 0xD4534,
  Command43 = 0xD4388,
  Command44 = 0xD487C,
  Command45 = 0xCB5D4,
  Command46 = 0xD3124,
  Command47 = 0xCCC68,
  Command48 = 0xCC958,
  Command49 = 0xCBECC,
  Command4A = 0xCB8F0,
  Command4B = 0xCB978,
  Command4C = 0xCBA1C,
  Command4D = 0xCBCB4,
  Command4E = 0xD6AE8,
  Command4F = 0xD6E50,
  Command50 = 0xD7260,
  Command51 = 0xD6C8C,
  Command52 = 0xD6D74,
  Command53 = 0xD6BF0,
  Command54 = 0xD5568,
  Command55 = 0xD4CBC,
  Command56 = 0xD4FFC,
  Command57 = 0xD56EC,
  Command58 = 0xD57B4,
  Command59 = 0xD5670,
  Command5A = 0xD680C,
  Command5B = 0xD6A40,
  Command5C = 0xD6070,
  Command5D = 0xD6154,
  Command5E = 0xD626C,
  Command5F = 0xD6304,
  Command60 = 0xCBE20,
  Command61 = 0xCC1C4,
  Command62 = 0xD5EE8,
  Command63 = 0xD65B4,
  Command64 = 0xD65C0,
  Command65 = 0xD6658,
  Command66 = 0xD6694,
  Command67 = 0xD6788
};
constexpr std::array<Consumer, 103> kConsumers{
    Consumer::Command01, Consumer::Command02, Consumer::Command03,
    Consumer::Command04, Consumer::Command05, Consumer::Command06,
    Consumer::Command07, Consumer::Command08, Consumer::Command09,
    Consumer::Command0A, Consumer::Command0B, Consumer::Command0C,
    Consumer::Command0D, Consumer::Command0E, Consumer::Command0F,
    Consumer::Command10, Consumer::Command11, Consumer::Command12,
    Consumer::Command13, Consumer::Command14, Consumer::Command15,
    Consumer::Command16, Consumer::Command17, Consumer::Command18,
    Consumer::Command19, Consumer::Command1A, Consumer::Command1B,
    Consumer::Command1C, Consumer::Command1D, Consumer::Command1E,
    Consumer::Command1F, Consumer::Command20, Consumer::Command21,
    Consumer::Command22, Consumer::Command23, Consumer::Command24,
    Consumer::Command25, Consumer::Command26, Consumer::Command27,
    Consumer::Command28, Consumer::Command29, Consumer::Command2A,
    Consumer::Command2B, Consumer::Command2C, Consumer::Command2D,
    Consumer::Command2E, Consumer::Command2F, Consumer::Command30,
    Consumer::Command31, Consumer::Command32, Consumer::Command33,
    Consumer::Command34, Consumer::Command35, Consumer::Command36,
    Consumer::Command37, Consumer::Command38, Consumer::Command39,
    Consumer::Command3A, Consumer::Command3B, Consumer::Command3C,
    Consumer::Command3D, Consumer::Command3E, Consumer::Command3F,
    Consumer::Command40, Consumer::Command41, Consumer::Command42,
    Consumer::Command43, Consumer::Command44, Consumer::Command45,
    Consumer::Command46, Consumer::Command47, Consumer::Command48,
    Consumer::Command49, Consumer::Command4A, Consumer::Command4B,
    Consumer::Command4C, Consumer::Command4D, Consumer::Command4E,
    Consumer::Command4F, Consumer::Command50, Consumer::Command51,
    Consumer::Command52, Consumer::Command53, Consumer::Command54,
    Consumer::Command55, Consumer::Command56, Consumer::Command57,
    Consumer::Command58, Consumer::Command59, Consumer::Command5A,
    Consumer::Command5B, Consumer::Command5C, Consumer::Command5D,
    Consumer::Command5E, Consumer::Command5F, Consumer::Command60,
    Consumer::Command61, Consumer::Command62, Consumer::Command63,
    Consumer::Command64, Consumer::Command65, Consumer::Command66,
    Consumer::Command67};
} // namespace fn
constexpr uint32_t kActivePacket = 0x10D0C0, kBusy = 0x10D8CC;
constexpr uint32_t kDispatchEntered = 0x111CAC, kDispatchTable = 0x10A21C;
constexpr uint32_t kOpcodeMask = 0xFFF, kFirstRoute = 0xCD90C,
                   kRouteStride = 16;
/** Dispatch exactly one native consumer selected by the packet's low12 bits.
 * Set +111CAC to1 before reading the packet, without an invented exit reset.
 * Codes1..103 keep native consumer ownership, arguments, full return result and
 * side effects. r3 is the original internal route address and r4 is the
 * original table base at the call boundary; neither is a synthesized player
 * argument. Code0 and masked codes104..4095 clear busy and preserve incoming
 * r2. For0, r4 retains table base; out-of-range codes retain1. No phase/packet
 * clearing or fallthrough dispatch is added. Restore guest ra/sp through the
 * exact16-byte frame; native internal labels remain generated and are not extra
 * swaps. */
void dispatchNativeAction(SwapCtx &x) {
  CallbackFrame<0> frame(x);
  x.c->r[4] = 1;
  x.at<uint32_t>(x.addr(kDispatchEntered)) = 1;
  const auto command = x.at<uint16_t>(x.addr(kActivePacket)) & kOpcodeMask;
  x.c->r[3] = command;
  x.c->r[1] = command <= fn::kConsumers.size();
  if (x.c->r[1]) {
    x.c->r[4] = x.addr(kDispatchTable);
    if (command) {
      const auto route = kFirstRoute + (command - 1) * kRouteStride;
      x.c->r[3] = x.addr(route);
      ctx::callAt(x, uint32_t(fn::kConsumers[command - 1]), route + 8);
      return;
    }
  }
  x.c->r[3] = ctx::upperAddress(x, kBusy);
  x.at<uint32_t>(x.addr(kBusy)) = 0;
}
SwapReg reg({"libduel_eng.DispatchNativeAction", "libduel_eng",
             offsetOf(0x09F390C4), dispatchNativeAction});
} // namespace
