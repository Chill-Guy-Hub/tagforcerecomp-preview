#pragma once
#include "../common/swap.h"
#include <array>
namespace duel_eng {
// Native aligned frame with a contiguous s0..sN range below the saved ra.
// ReturnOffset defaults to the final word; some native frames keep locals above
// the saved registers. Their explicit offset preserves that original layout.
// Other guest bytes remain untouched.
template <unsigned SavedCount, unsigned FrameBytes = 16,
          unsigned ReturnOffset = FrameBytes - 4>
class CallbackFrame {
  static_assert(FrameBytes % 16 == 0 && SavedCount <= 8);
  static_assert(ReturnOffset % 4 == 0 && ReturnOffset >= SavedCount * 4);
  static_assert(ReturnOffset + 4 <= FrameBytes);
  struct SavedRegisters {
    std::array<uint32_t, SavedCount + 1> values;
  };
  static_assert(sizeof(SavedRegisters) == 4 * (SavedCount + 1));
  SwapCtx &x_;
  GuestStack frame_;
  uint32_t address() const {
    return frame_.addr() + ReturnOffset - 4 * SavedCount;
  }

public:
  explicit CallbackFrame(SwapCtx &x) : x_(x), frame_(x, FrameBytes) {
    auto &saved = x.at<SavedRegisters>(address()).values;
    saved[SavedCount] = x.c->r[31];
    for (unsigned j = SavedCount; j > 0; --j)
      saved[j - 1] = x.c->r[16 + j - 1];
  }
  CallbackFrame(const CallbackFrame &) = delete;
  CallbackFrame &operator=(const CallbackFrame &) = delete;
  ~CallbackFrame() {
    const auto saved = x_.at<SavedRegisters>(address()).values;
    x_.c->r[31] = saved[SavedCount];
    for (unsigned j = SavedCount; j > 0; --j)
      x_.c->r[16 + j - 1] = saved[j - 1];
  }
};
} // namespace duel_eng
