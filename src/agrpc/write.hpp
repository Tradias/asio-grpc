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

#ifndef AGRPC_AGRPC_WRITE_HPP
#define AGRPC_AGRPC_WRITE_HPP

#include <agrpc/detail/default_completion_token.hpp>
#include <agrpc/detail/forward.hpp>
#include <grpcpp/support/async_unary_call.h>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
/**
 * @brief (experimental) Reactor writing in form of a function object
 */
struct WriteFn
{
    /**
     * @brief (experimental) Write to a BasicServerWriteReactor
     *
     * Equivalent to performing `reactor.initiate_write(response, options)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Response, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicServerWriteReactor<Response, Executor>& reactor, const Response& response,
                              grpc::WriteOptions options, CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_write(response, options);
        return reactor.wait_for_write(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a BasicServerWriteReactor (default WriteOptions)
     *
     * Equivalent to performing `reactor.initiate_write(response)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Response, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicServerWriteReactor<Response, Executor>& reactor, const Response& response,
                              CompletionToken&& token = CompletionToken{}) const
    {
        return (*this)(reactor, response, grpc::WriteOptions{}, static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a BasicServerBidiReactor
     *
     * Equivalent to performing `reactor.initiate_write(response, options)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicServerBidiReactor<Request, Response, Executor>& reactor,
                              const Response& response, grpc::WriteOptions options,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_write(response, options);
        return reactor.wait_for_write(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a BasicServerBidiReactor (default WriteOptions)
     *
     * Equivalent to performing `reactor.initiate_write(response)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicServerBidiReactor<Request, Response, Executor>& reactor,
                              const Response& response, CompletionToken&& token = CompletionToken{}) const
    {
        return (*this)(reactor, response, grpc::WriteOptions{}, static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a BasicClientWriteReactor
     *
     * Equivalent to performing `reactor.initiate_write(request, options)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientWriteReactor<Request, Executor>& reactor, const Request& req,
                              grpc::WriteOptions options, CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_write(req, options);
        return reactor.wait_for_write(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a BasicClientWriteReactor (default WriteOptions)
     *
     * Equivalent to performing `reactor.initiate_write(request)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientWriteReactor<Request, Executor>& reactor, const Request& req,
                              CompletionToken&& token = CompletionToken{}) const
    {
        return (*this)(reactor, req, grpc::WriteOptions{}, static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a BasicClientBidiReactor
     *
     * Equivalent to performing `reactor.initiate_write(request, options)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientBidiReactor<Request, Response, Executor>& reactor, const Request& req,
                              grpc::WriteOptions options, CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_write(req, options);
        return reactor.wait_for_write(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a BasicClientBidiReactor (default WriteOptions)
     *
     * Equivalent to performing `reactor.initiate_write(request)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientBidiReactor<Request, Response, Executor>& reactor, const Request& req,
                              CompletionToken&& token = CompletionToken{}) const
    {
        return (*this)(reactor, req, grpc::WriteOptions{}, static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Write to a streaming rpc within a callback coroutine
     *
     * When awaited within a callback coroutine effectively performs @link agrpc::initiate_write `co_await
     * agrpc::initiate_write(response)` @endlink followed up `co_await agrpc::wait_for_write`.
     *
     * @snippet server_callback_20.cpp server-rpc-client-streaming-callback-coroutine-short
     *
     * @since 3.8.0
     */
    template <class Response>
    detail::WriteArg<Response> operator()(Response& response, grpc::WriteOptions options = {}) const noexcept
    {
        return {response, options};
    }
};
}  // namespace detail

/**
 * @brief (experimental) Write to a streaming rpc
 *
 * @link detail::WriteFn
 * Client and server-side function to write to streaming rpcs.
 * @endlink
 *
 * @since 3.8.0
 * @ingroup callback_api_helper
 */
inline constexpr detail::WriteFn write{};

AGRPC_NAMESPACE_END

#include <agrpc/detail/epilogue.hpp>

#endif  // AGRPC_AGRPC_WRITE_HPP
