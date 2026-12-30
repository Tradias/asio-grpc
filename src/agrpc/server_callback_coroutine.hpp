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

#ifndef AGRPC_AGRPC_SERVER_CALLBACK_COROUTINE_HPP
#define AGRPC_AGRPC_SERVER_CALLBACK_COROUTINE_HPP

#include <agrpc/detail/server_callback_coroutine.hpp>
#include <grpcpp/server_context.h>

#include <coroutine>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

/**
 * @brief (experimental) Get underlying reactor within callback coroutine
 *
 * Returns the reactor associated with the current rpc when awaiting within a callback coroutine.
 *
 * Example:
 *
 * @snippet server_callback_20.cpp server-rpc-unary-callback-coroutine
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
inline constexpr detail::GetReactorArg get_reactor{};

/**
 * @brief (experimental) Initiate sending of initial metadata within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `(co_await
 * agrpc::get_reactor).initiate_send_initial_metadata()`.
 *
 * @see BasicServerUnaryReactor::initiate_send_initial_metadata
 *
 * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
[[nodiscard]] inline detail::InitiateSendInitialMetadataArg initiate_send_initial_metadata() noexcept { return {}; }

/**
 * @brief (experimental) Wait for sending initial metadata within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `co_await (co_await
 * agrpc::get_reactor).wait_for_send_initial_metadata()`.
 *
 * @see BasicServerUnaryReactor::wait_for_send_initial_metadata
 *
 * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine
 *
 * **Per-Operation Cancellation**
 *
 * All. Cancellation will merely interrupt the act of waiting and does not cancel the underlying rpc.
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
inline constexpr detail::WaitForSendInitialMetadataArg wait_for_send_initial_metadata{};

/**
 * @brief (experimental) Initiate finishing of rpc within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `(co_await
 * agrpc::get_reactor).initiate_finish(std::move(status))`.
 *
 * @see BasicServerUnaryReactor::initiate_finish
 *
 * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
[[nodiscard]] inline detail::InitiateFinishArg initiate_finish(grpc::Status status) noexcept
{
    return {std::move(status)};
}

/**
 * @brief (experimental) Wait for finish within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `co_await (co_await
 * agrpc::get_reactor).wait_for_finish()`.
 *
 * @see BasicServerUnaryReactor::wait_for_finish
 *
 * @snippet server_callback_20.cpp server-rpc-unary-callback-coroutine
 *
 * **Per-Operation Cancellation**
 *
 * All. Cancellation will merely interrupt the act of waiting and does not cancel the underlying rpc.
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
inline constexpr detail::WaitForFinishArg wait_for_finish{};

/**
 * @brief (experimental) Initiate reading a message within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `(co_await
 * agrpc::get_reactor).initiate_read(request)`.
 *
 * @see BasicServerReadReactor::initiate_read
 *
 * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
template <class Request>
[[nodiscard]] inline detail::InitiateReadArg<Request> initiate_read(Request& request) noexcept
{
    return {request};
}

/**
 * @brief (experimental) Wait for read within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `co_await (co_await
 * agrpc::get_reactor).wait_for_read()`.
 *
 * @see BasicServerReadReactor::wait_for_read
 *
 * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine
 *
 * **Per-Operation Cancellation**
 *
 * All. Cancellation will merely interrupt the act of waiting and does not cancel the underlying rpc.
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
inline constexpr detail::WaitForReadArg wait_for_read{};

/**
 * @brief (experimental) Initiate writing a message within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `(co_await
 * agrpc::get_reactor).initiate_write(response)`.
 *
 * @see BasicServerWriteReactor::initiate_write
 *
 * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
template <class Response>
[[nodiscard]] inline detail::InitiateWriteArg<Response> initiate_write(Response& response) noexcept
{
    return {response};
}

/**
 * @brief (experimental) Wait for write within callback coroutine
 *
 * When awaited within a callback coroutine effectively performs `co_await (co_await
 * agrpc::get_reactor).wait_for_write()`.
 *
 * @see BasicServerWriteReactor::wait_for_write
 *
 * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine
 *
 * **Per-Operation Cancellation**
 *
 * All. Cancellation will merely interrupt the act of waiting and does not cancel the underlying rpc.
 *
 * @since 3.8.0
 * @ingroup server_callback_coroutine
 */
inline constexpr detail::WaitForWriteArg wait_for_write{};

AGRPC_NAMESPACE_END

template <class Service, class Request, class Response>
struct std::coroutine_traits<grpc::ServerUnaryReactor*, Service, grpc::CallbackServerContext*, const Request*,
                             Response*>
{
    using promise_type = agrpc::detail::ServerReactorPromiseType<
        agrpc::BasicServerUnaryReactor<agrpc::detail::ServiceExecutorTypeT<Service>>>;
};

template <class Service, class Request, class Response>
struct std::coroutine_traits<grpc::ServerReadReactor<Request>*, Service, grpc::CallbackServerContext*, Response*>
{
    using promise_type = agrpc::detail::ServerReactorPromiseType<
        agrpc::BasicServerReadReactor<Request, agrpc::detail::ServiceExecutorTypeT<Service>>>;
};

template <class Service, class Request, class Response>
struct std::coroutine_traits<grpc::ServerWriteReactor<Response>*, Service, grpc::CallbackServerContext*, const Request*>
{
    using promise_type = agrpc::detail::ServerReactorPromiseType<
        agrpc::BasicServerWriteReactor<Response, agrpc::detail::ServiceExecutorTypeT<Service>>>;
};

template <class Service, class Request, class Response>
struct std::coroutine_traits<grpc::ServerBidiReactor<Request, Response>*, Service, grpc::CallbackServerContext*>
{
    using promise_type = agrpc::detail::ServerReactorPromiseType<
        agrpc::BasicServerBidiReactor<Request, Response, agrpc::detail::ServiceExecutorTypeT<Service>>>;
};

#endif  // AGRPC_AGRPC_SERVER_CALLBACK_COROUTINE_HPP
