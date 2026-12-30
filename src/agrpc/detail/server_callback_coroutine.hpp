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

#ifndef AGRPC_DETAIL_SERVER_CALLBACK_COROUTINE_HPP
#define AGRPC_DETAIL_SERVER_CALLBACK_COROUTINE_HPP

#include <agrpc/detail/asio_forward.hpp>
#include <agrpc/detail/association.hpp>
#include <agrpc/detail/reactor_ptr.hpp>
#include <agrpc/detail/reactor_ptr_type.hpp>
#include <agrpc/detail/ref_counted_reactor.hpp>
#include <agrpc/server_callback.hpp>

#include <coroutine>

#ifdef AGRPC_BOOST_ASIO
#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
// #include <boost/asio/experimental/coro.hpp>
#include <boost/asio/system_executor.hpp>
#include <boost/cobalt/op.hpp>
#else
#ifdef AGRPC_STANDALONE_ASIO
#include <asio/system_executor.hpp>
#endif

#include <agrpc/use_sender.hpp>
#endif

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
struct GetReactorArg
{
};

struct InitiateFinishArg
{
    grpc::Status status_;
};

struct WaitForFinishArg
{
};

struct InitiateSendInitialMetadataArg
{
};

struct WaitForSendInitialMetadataArg
{
};

template <class Request>
struct InitiateReadArg
{
    Request& request_;
};

struct WaitForReadArg
{
};

template <class Request>
struct ReadArg
{
    Request& request_;
};

template <class Response>
struct InitiateWriteArg
{
    Response& response_;
};

struct WaitForWriteArg
{
};

template <class Response>
struct WriteArg
{
    Response& response_;
    grpc::WriteOptions options_;
};

#ifdef AGRPC_BOOST_ASIO
template <class Service>
using ServiceExecutorTypeT = asio::associated_executor_t<detail::RemoveCrefT<Service>, asio::system_executor>;
#else
template <class Service>
using ServiceExecutorTypeT = void;
#endif

#ifdef AGRPC_BOOST_ASIO
template <class Executor>
struct EnableAwaitExecutor : boost::cobalt::enable_await_executor<EnableAwaitExecutor<Executor>>
{
    using executor_type = Executor;

    const executor_type& get_executor() const noexcept { return executor_; }

    const Executor& executor_;
};
#endif

template <class Reactor>
union ServerReactorPromiseType
{
  private:
    using R = detail::RefCountedReactorTypeT<Reactor>;
    using Handle = std::coroutine_handle<ServerReactorPromiseType>;

    static constexpr auto& COMPLETION_TOKEN =
#ifdef AGRPC_BOOST_ASIO
        boost::cobalt::use_op;
#else
        agrpc::use_sender;
#endif

  public:
#ifdef AGRPC_BOOST_ASIO
    using executor_type = typename Reactor::executor_type;
#endif

    static void* operator new(std::size_t size) { return ::operator new(size); }

    static void operator delete(void* ptr) noexcept
    {
        auto& self = Handle::from_address(ptr).promise();
        self.reactor_.decrement_ref_count();
    }

    template <class Service, class... Args>
    explicit ServerReactorPromiseType([[maybe_unused]] Service&& service, Args&&...)
    {
        ReactorAccess::initialize_reactor(reactor_,
#if defined(AGRPC_BOOST_ASIO) || defined(AGRPC_STANDALONE_ASIO)
                                          asio::get_associated_executor(service, asio::system_executor{}),
#else
                                          detail::Empty{},
#endif
                                          &deallocate);
    }

    ~ServerReactorPromiseType() {}

    auto* get_return_object() noexcept { return reactor_.get(); }

    std::suspend_never initial_suspend() const noexcept { return {}; }

    void return_void() const noexcept {}

    void unhandled_exception() noexcept { reactor_.maybe_finish({grpc::StatusCode::INTERNAL, "Unhandled exception"}); }

    std::suspend_never final_suspend() const noexcept { return {}; }

    decltype(auto) get_executor() noexcept { return reactor_.get_executor(); }

#ifdef AGRPC_BOOST_ASIO
    template <class... Args, class Initiation, class... InitArgs>
    auto await_transform(asio::deferred_async_operation<void(Args...), Initiation, InitArgs...> op)
    {
        return boost::cobalt::enable_await_deferred{}.await_transform(std::move(op));
    }

    auto await_transform(boost::cobalt::this_coro::executor_t v)
    {
        return EnableAwaitExecutor<executor_type>{{}, get_executor()}.await_transform(v);
    }

    // template <class Yield, class Return, class Executor, class Allocator>
    // auto await_transform(asio::experimental::coro<Yield, Return, Executor, Allocator>& c)
    // {
    //     return c.async_resume(boost::cobalt::use_op);
    // }

    // template <class Yield, class Return, class Executor, class Allocator, class... Args>
    // auto await_transform(asio::experimental::coro<Yield, Return, Executor, Allocator> c, Args&&...)
    // {
    //     return c.async_resume(boost::cobalt::use_op);
    // }

    template <class T, class Executor>
    auto await_transform(asio::awaitable<T, Executor> c)
    {
        return asio::co_spawn(get_executor(), std::move(c), boost::cobalt::use_op);
    }
#endif

    auto await_transform(detail::GetReactorArg) noexcept
    {
        struct Awaitable
        {
            constexpr bool await_ready() const noexcept { return true; }
            void await_suspend(std::coroutine_handle<>) const noexcept {}
            constexpr Reactor& await_resume() const noexcept { return reactor_; }

            Reactor& reactor_;
        };
        return Awaitable{reactor_};
    }

    std::suspend_never await_transform(detail::InitiateSendInitialMetadataArg) noexcept
    {
        reactor_.initiate_send_initial_metadata();
        return {};
    }

    auto await_transform(detail::WaitForSendInitialMetadataArg) noexcept
    {
        return await_transform(reactor_.wait_for_send_initial_metadata(COMPLETION_TOKEN));
    }

    template <class Request>
    std::suspend_never await_transform(detail::InitiateReadArg<Request> arg) noexcept
    {
        reactor_.initiate_read(arg.request_);
        return {};
    }

    auto await_transform(detail::WaitForReadArg) noexcept
    {
        return await_transform(reactor_.wait_for_read(COMPLETION_TOKEN));
    }

    template <class Request>
    auto await_transform(detail::ReadArg<Request> arg) noexcept
    {
        reactor_.initiate_read(arg.request_);
        return await_transform(WaitForReadArg{});
    }

    template <class Response>
    std::suspend_never await_transform(detail::InitiateWriteArg<Response> arg) noexcept
    {
        reactor_.initiate_write(arg.response_);
        return {};
    }

    auto await_transform(detail::WaitForWriteArg) noexcept
    {
        return await_transform(reactor_.wait_for_write(COMPLETION_TOKEN));
    }

    template <class Response>
    auto await_transform(detail::WriteArg<Response> arg) noexcept
    {
        reactor_.initiate_write(arg.response_, arg.options_);
        return await_transform(WaitForWriteArg{});
    }

    std::suspend_never await_transform(detail::InitiateFinishArg arg) noexcept
    {
        reactor_.initiate_finish(std::move(arg.status_));
        return {};
    }

    auto await_transform(detail::WaitForFinishArg) noexcept
    {
        return await_transform(reactor_.wait_for_finish(COMPLETION_TOKEN));
    }

    template <class Arg>
    decltype(auto) await_transform(Arg&& arg)
    {
        if constexpr (exec::is_sender_v<Arg>)
        {
            return exec::as_awaitable(static_cast<Arg&&>(arg), *this);
        }
        else
        {
            return static_cast<Arg&&>(arg);
        }
    }

    static std::coroutine_handle<> unhandled_done() noexcept { return std::noop_coroutine(); }

    static std::coroutine_handle<> unhandled_stopped() noexcept { return std::noop_coroutine(); }

  private:
    static void deallocate(detail::RefCountedReactorBase<Reactor>* ptr) noexcept
    {
        // static_assert(
        //     std::is_pointer_interconvertible_with_class<ServerReactorPromiseType>(&ServerReactorPromiseType::reactor_));
        auto& self = *reinterpret_cast<ServerReactorPromiseType*>(static_cast<R*>(ptr));
        ReactorAccess::destroy_executor(*ptr);
        self.reactor_.~R();
        ::operator delete(Handle::from_promise(self).address());
    }

    R reactor_{detail::ReactorAccess::create<R>()};
};
}

AGRPC_NAMESPACE_END

#endif  // AGRPC_DETAIL_SERVER_CALLBACK_COROUTINE_HPP
