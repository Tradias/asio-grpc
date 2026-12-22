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

#ifndef AGRPC_DETAIL_EXECUTION_ASIO_HPP
#define AGRPC_DETAIL_EXECUTION_ASIO_HPP

#include <agrpc/detail/asio_forward.hpp>
#include <agrpc/detail/utility.hpp>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
struct UnstoppableToken
{
    static constexpr bool stop_possible() noexcept { return false; }

    static constexpr bool stop_requested() noexcept { return false; }
};

namespace exec
{
template <class Object>
decltype(auto) get_allocator(const Object& object)
{
    return asio::get_associated_allocator(object);
}

template <class Env>
using allocator_of_t = asio::associated_allocator_t<Env>;

struct GetSchedulerFn
{
    template <class Object>
    decltype(auto) operator()(const Object& object) const
    {
        return asio::get_associated_executor(object);
    }
};

inline constexpr GetSchedulerFn get_scheduler{};

struct receiver_t
{
};
struct operation_state_t
{
};

template <class Sender>
inline constexpr bool is_sender_v = true;

template <class Sender, class Receiver>
auto connect(Sender&& sender, Receiver&& receiver) noexcept(
    noexcept(static_cast<Sender&&>(sender).connect(static_cast<Receiver&&>(receiver))))
{
    return static_cast<Sender&&>(sender).connect(static_cast<Receiver&&>(receiver));
}

template <class Sender, class Receiver>
using connect_result_t = decltype(exec::connect(std::declval<Sender>(), std::declval<Receiver>()));

template <class Receiver>
void set_done(Receiver&& receiver) noexcept
{
    static_cast<Receiver&&>(receiver).set_done();
}

template <class Receiver, class... T>
void set_error(Receiver&& receiver, T&&... t) noexcept
{
    static_cast<Receiver&&>(receiver).set_error(static_cast<T&&>(t)...);
}

template <class Receiver, class... T>
void set_value(Receiver&& receiver, T&&... t) noexcept
{
    static_cast<Receiver&&>(receiver).set_value(static_cast<T&&>(t)...);
}

template <class OperationState>
void start(OperationState&& state) noexcept
{
    static_cast<OperationState&&>(state).start();
}

template <class Receiver>
constexpr UnstoppableToken get_stop_token(const Receiver&) noexcept
{
    return {};
}

template <class>
using stop_token_type_t = UnstoppableToken;

template <class Env>
using stop_token_of_t = typename Env::StopToken;

template <class T, class = void>
inline constexpr bool stoppable_token = false;

template <class T>
inline constexpr bool stoppable_token<T, decltype((void)std::declval<T>().stop_possible())> = true;

template <class T, class = void>
inline constexpr bool unstoppable_token = false;

template <class T>
using UnstoppableTokenHelper = std::bool_constant<(T{}.stop_possible())>;

template <class T>
inline constexpr bool unstoppable_token<T, decltype((void)std::declval<T>().stop_possible())> =
    UnstoppableTokenHelper<T>::value;

template <class StopTokenT, class AllocatorT>
struct Env
{
    using StopToken = StopTokenT;
    using Allocator = AllocatorT;
};

template <class Receiver>
Env<UnstoppableToken, allocator_of_t<Receiver>> get_env(const Receiver&) noexcept
{
    return {};
}

template <class Receiver>
using env_of_t = decltype(exec::get_env(std::declval<Receiver>()));

namespace detail
{
template <class T>
constexpr T tag_t_helper(const T&);
}

template <auto& CPO>
using tag_t = decltype(detail::tag_t_helper(CPO));

struct inline_scheduler
{
};

template <class Arg, class Promise>
Arg&& as_awaitable(Arg&& arg, Promise&) noexcept
{
    return static_cast<Arg&&>(arg);
}
}  // namespace exec
}  // namespace detail

AGRPC_NAMESPACE_END

#endif  // AGRPC_DETAIL_EXECUTION_ASIO_HPP
