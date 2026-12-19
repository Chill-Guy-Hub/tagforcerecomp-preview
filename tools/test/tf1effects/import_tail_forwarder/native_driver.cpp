/* Test driver: the shared bridge plus a controlled double for the import call. The
 * import is reported to the oracle as a boundary at its stub offset in the module. */
#include "../common/native_caller_driver.h"
static constexpr uint32_t kImportStubOffset = 0x9F671B8 - 0x9E6B800;
uint32_t SwapCtx::callNidKeepRegs(uint32_t) {
  callback(kImportStubOffset, c->r, &c->hi, &c->lo);
  return c->r[2];
}
