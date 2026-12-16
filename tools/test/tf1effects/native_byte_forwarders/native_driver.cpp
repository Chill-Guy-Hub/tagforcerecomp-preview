#include "../common/native_caller_driver.h"
// The standalone fixture controls guest callbacks through the same ABI bridge.
uint32_t SwapCtx::callAddr(uint32_t address, uint32_t a0, uint32_t a1,
                           uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                           uint32_t a6, uint32_t a7) {
  return callLocal(address - base, a0, a1, a2, a3, a4, a5, a6, a7);
}
