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
 * @brief Server/ClientRPC and Reactor writing in form of a function object
 */
struct WriteFn
{
    /**
     * @brief Write to a ServerWriteReactor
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
     * @brief Write to a ServerWriteReactor (default WriteOptions)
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
     * @brief Write to a ServerBidiReactor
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
     * @brief Write to a ServerBidiReactor (default WriteOptions)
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
     * @brief Write to a ClientWriteReactor
     *
     * Equivalent to performing `reactor.initiate_write(request, options)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientWriteReactor<Request, Executor>& reactor, const Request& request,
                              grpc::WriteOptions options, CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_write(request, options);
        return reactor.wait_for_write(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief Write to a ClientWriteReactor (default WriteOptions)
     *
     * Equivalent to performing `reactor.initiate_write(request)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientWriteReactor<Request, Executor>& reactor, const Request& request,
                              CompletionToken&& token = CompletionToken{}) const
    {
        return (*this)(reactor, request, grpc::WriteOptions{}, static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief Write to a ClientBidiReactor
     *
     * Equivalent to performing `reactor.initiate_write(request, options)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientBidiReactor<Request, Response, Executor>& reactor,
                              const Request& request, grpc::WriteOptions options,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_write(request, options);
        return reactor.wait_for_write(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief Write to a ClientBidiReactor (default WriteOptions)
     *
     * Equivalent to performing `reactor.initiate_write(request)` followed by `reactor.wait_for_write(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientBidiReactor<Request, Response, Executor>& reactor,
                              const Request& request, CompletionToken&& token = CompletionToken{}) const
    {
        return (*this)(reactor, request, grpc::WriteOptions{}, static_cast<CompletionToken&&>(token));
    }
};
}  // namespace detail

/**
 * @brief Write to a streaming rpcs
 *
 * @link detail::WriteFn
 * Client and server-side function to write to streaming rpcs.
 * @endlink
 *
 * @since 3.8.0
 */
inline constexpr detail::WriteFn write{};

AGRPC_NAMESPACE_END

#include <agrpc/detail/epilogue.hpp>

#endif  // AGRPC_AGRPC_WRITE_HPP
