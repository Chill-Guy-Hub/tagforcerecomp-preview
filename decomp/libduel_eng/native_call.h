#pragma once
#include "next_callbacks.h"
namespace duel_eng::next_callbacks {
// Upper half used by a relocated LUI with a sign-extended low immediate.
// This scratch-register residue remains visible at some native call boundaries.
inline uint32_t upperAddress(SwapCtx &x, uint32_t offset) {
  return (x.addr(offset) + 0x8000u) & 0xFFFF0000u;
}
// Model a native call's return site without discarding residual arguments.
// The return offset belongs to the current module copy, not a host address.
inline void callAt(SwapCtx &x, uint32_t callee, uint32_t returnOffset) {
  x.c->r[31] = x.addr(returnOffset);
  call(x, callee);
}
} // namespace duel_eng::next_callbacks
