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

#ifndef AGRPC_DETAIL_REACTOR_PTR_HPP
#define AGRPC_DETAIL_REACTOR_PTR_HPP

#include <agrpc/detail/allocate.hpp>
#include <agrpc/detail/forward.hpp>
#include <agrpc/detail/reactor_ptr_type.hpp>
#include <agrpc/detail/utility.hpp>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
template <class Reactor>
using ReactorDeallocateFn = void (*)(Reactor*) noexcept;

struct ReactorAccess
{
  private:
    template <class Reactor, class... Args>
    static auto is_constructible(int) -> decltype(Reactor{std::declval<Args>()...}, std::true_type{});

    template <class Reactor, class... Args>
    static auto is_constructible(long) -> std::false_type;

  public:
    template <class Reactor, class... Args>
    static constexpr bool IS_CONSTRUCTIBLE = decltype(ReactorAccess::is_constructible<Reactor, Args...>(0))::value;

    template <class Reactor>
    static Reactor create()
    {
        return Reactor{};
    }

    template <class Ptr, class Allocator, class... Args>
    static auto make_ptr(Allocator allocator, Args&&... args)
    {
        return Ptr{detail::allocate<ReactorPtrAllocation<typename Ptr::ValueType, Allocator>>(
                       allocator, allocator, static_cast<Args&&>(args)...)
                       .extract()
                       ->ptr()};
    }

    template <class Executor, class Arg>
    static void set_executor(detail::ReactorExecutorBase<Executor>& base, Arg&& arg)
    {
        ::new (static_cast<void*>(&base.executor_)) Executor(static_cast<Arg&&>(arg));
    }

    template <class Arg>
    static void set_executor(detail::ReactorExecutorBase<void>&, Arg&&)
    {
    }

    template <class Executor>
    static void destroy_executor(detail::ReactorExecutorBase<Executor>& base) noexcept
    {
        base.executor_.~Executor();
    }

    static void destroy_executor(detail::ReactorExecutorBase<void>&) noexcept {}

    template <class Reactor, class Executor>
    static void initialize_reactor(detail::RefCountedReactorBase<Reactor>& reactor, Executor&& executor,
                                   ReactorDeallocateFn<detail::RefCountedReactorBase<Reactor>> deallocate)
    {
        ReactorAccess::set_executor(reactor, static_cast<Executor&&>(executor));
        reactor.set_deallocate_function(deallocate);
    }

    template <class Reactor>
    static void rpc_started(Reactor& reactor) noexcept
    {
        static_cast<detail::RefCountedReactorBase<Reactor>&>(reactor).rpc_started();
    }
};

template <class RefCountedReactor, class Allocator>
class ReactorPtrAllocation : private RefCountedReactor, private detail::EmptyBaseOptimization<Allocator>
{
  public:
    template <class Executor, class... Args>
    ReactorPtrAllocation(Allocator allocator, Executor&& executor, Args&&... args)
        : RefCountedReactor(static_cast<Args&&>(args)...),
          detail::EmptyBaseOptimization<Allocator>(static_cast<Allocator&&>(allocator))
    {
        ReactorAccess::initialize_reactor(*this, static_cast<Executor&&>(executor), &deallocate);
    }

    RefCountedReactor* ptr() noexcept { return this; }

  private:
    static void deallocate(GetRefCountedReactorBaseT<RefCountedReactor>* ptr) noexcept
    {
        auto& self = *static_cast<ReactorPtrAllocation*>(ptr);
        ReactorAccess::destroy_executor(*ptr);
        [[maybe_unused]] detail::AllocationGuard g{self,
                                                   static_cast<detail::EmptyBaseOptimization<Allocator>&>(self).get()};
    }
};
}

AGRPC_NAMESPACE_END

#endif  // AGRPC_DETAIL_REACTOR_PTR_HPP
