// Copyright 2026 Dennis Hezel
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef AGRPC_DETAIL_SPLIT_REF_COUNT_HPP
#define AGRPC_DETAIL_SPLIT_REF_COUNT_HPP

#include <atomic>
#include <cstddef>
#include <limits>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
template <std::size_t ReservedMsbBits>
class SplitRefCount
{
  private:
    static_assert(ReservedMsbBits > 0 && ReservedMsbBits < std::numeric_limits<std::size_t>::digits);

    static constexpr std::size_t SHIFT = std::numeric_limits<std::size_t>::digits - ReservedMsbBits;
    static constexpr std::size_t HIGH_ONE = std::size_t{1} << SHIFT;
    static constexpr std::size_t LOW_MASK = HIGH_ONE - 1;

  public:
    explicit SplitRefCount(std::size_t high_count, std::size_t low_count) noexcept
        : ref_count_((high_count * HIGH_ONE) + low_count)
    {
    }

    void increment_low() noexcept { ref_count_.fetch_add(1, std::memory_order_relaxed); }

    [[nodiscard]] bool decrement_low() noexcept
    {
        return 1 == (ref_count_.fetch_sub(1, std::memory_order_acq_rel) & LOW_MASK);
    }

    void increment_high() noexcept { ref_count_.fetch_add(HIGH_ONE, std::memory_order_relaxed); }

    // Returns true when the high count drops to 0 and the low count is also 0.
    [[nodiscard]] bool decrement_high() noexcept
    {
        return HIGH_ONE == ref_count_.fetch_sub(HIGH_ONE, std::memory_order_acq_rel);
    }

  private:
    std::atomic_size_t ref_count_;
};
}

AGRPC_NAMESPACE_END

#endif  // AGRPC_DETAIL_SPLIT_REF_COUNT_HPP
