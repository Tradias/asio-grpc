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

#ifndef AGRPC_AGRPC_READ_HPP
#define AGRPC_AGRPC_READ_HPP

#include <agrpc/detail/default_completion_token.hpp>
#include <agrpc/detail/forward.hpp>
#include <agrpc/grpc_executor.hpp>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
/**
 * @brief Server/ClientRPC and Reactor reading in form of a function object
 */
struct ReadFn
{
    /**
     * @brief Read from a ServerRPC
     *
     * Equivalent to performing `rpc.read(req, token)`.
     *
     * @since 2.7.0
     */
    template <auto RequestRPC, class Traits, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::ServerRPC<RequestRPC, Traits, Executor>& rpc,
                              typename agrpc::ServerRPC<RequestRPC, Traits, Executor>::Request& req,
                              CompletionToken&& token = CompletionToken{}) const
        noexcept(noexcept(rpc.read(req, static_cast<CompletionToken&&>(token))))
    {
        return rpc.read(req, static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief Read from a ClientRPC
     *
     * Equivalent to performing `rpc.read(response, token)`.
     *
     * @since 2.7.0
     */
    template <auto PrepareAsync, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::ClientRPC<PrepareAsync, Executor>& rpc,
                              typename agrpc::ClientRPC<PrepareAsync, Executor>::Response& response,
                              CompletionToken&& token = CompletionToken{}) const
        noexcept(noexcept(rpc.read(response, static_cast<CompletionToken&&>(token))))
    {
        return rpc.read(response, static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Read from a BasicServerReadReactor
     *
     * Equivalent to performing `reactor.initiate_read(request)` followed by `reactor.wait_for_read(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicServerReadReactor<Request, Executor>& reactor, Request& req,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_read(req);
        return reactor.wait_for_read(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Read from a BasicServerBidiReactor
     *
     * Equivalent to performing `reactor.initiate_read(request)` followed by `reactor.wait_for_read(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicServerBidiReactor<Request, Response, Executor>& reactor, Request& req,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_read(req);
        return reactor.wait_for_read(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Read from a BasicClientReadReactor
     *
     * Equivalent to performing `reactor.initiate_read(response)` followed by `reactor.wait_for_read(token)`
     *
     * @since 3.8.0
     */
    template <class Response, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientReadReactor<Response, Executor>& reactor, Response& response,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_read(response);
        return reactor.wait_for_read(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Read from a BasicClientBidiReactor
     *
     * Equivalent to performing `reactor.initiate_read(response)` followed by `reactor.wait_for_read(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientBidiReactor<Request, Response, Executor>& reactor, Response& response,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_read(response);
        return reactor.wait_for_read(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Read from a streaming rpc within a callback coroutine
     *
     * When awaited within a callback coroutine effectively performs @link agrpc::initiate_read `co_await
     * agrpc::initiate_read(request)` @endlink followed up `co_await agrpc::wait_for_read`.
     *
     * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine-short
     *
     * @since 3.8.0
     */
    template <class Request>
    detail::ReadArg<Request> operator()(Request& request) const noexcept
    {
        return {request};
    }
};
}  // namespace detail

/**
 * @brief Read from a streaming rpc
 *
 * @link detail::ReadFn
 * Client and server-side function to read from streaming rpcs.
 * @endlink
 *
 * @ingroup callback_api_helper
 */
inline constexpr detail::ReadFn read{};

AGRPC_NAMESPACE_END

#include <agrpc/detail/epilogue.hpp>

#endif  // AGRPC_AGRPC_READ_HPP
