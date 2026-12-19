/* Test driver: the shared bridge plus controlled doubles for libehsys imports.
 * Each import is reported to the oracle as a boundary at its stub offset. */
#include "../common/native_caller_driver.h"
static uint32_t importStubOffset(uint32_t nid) {
  constexpr uint32_t base = 0x9E6B800;
  switch (nid) {
  case 0x98E07D26: return 0x9F678F0 - base;
  case 0x747753B8: return 0x9F67920 - base;
  case 0x0A67ED6C: return 0x9F67970 - base;
  case 0xE5738C32: return 0x9F67950 - base;
  case 0xA64E402F: return 0x9F67278 - base;
  }
  std::abort();
}
uint32_t SwapCtx::callNidKeepRegs(uint32_t nid) {
  callback(importStubOffset(nid), c->r, &c->hi, &c->lo);
  return c->r[2];
}
