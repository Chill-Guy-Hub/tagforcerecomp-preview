#pragma once
#include "next_callbacks.h"
namespace duel_eng::next_callbacks {
// Model a native call's return site without discarding residual arguments.
// The return offset belongs to the current module copy, not a host address.
inline void callAt(SwapCtx &x, uint32_t callee, uint32_t returnOffset) {
  x.c->r[31] = x.addr(returnOffset);
  call(x, callee);
}
} // namespace duel_eng::next_callbacks
