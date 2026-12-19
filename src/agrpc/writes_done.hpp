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

#ifndef AGRPC_AGRPC_WRITES_DONE_HPP
#define AGRPC_AGRPC_WRITES_DONE_HPP

#include <agrpc/detail/default_completion_token.hpp>
#include <agrpc/detail/forward.hpp>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
/**
 * @brief (experimental) Reactor signaling of writes done in form of a function object
 */
struct WritesDoneFn
{
    /**
     * @brief (experimental) Signal writes done to a BasicClientWriteReactor
     *
     * Equivalent to performing `reactor.initiate_writes_done()` followed by `reactor.wait_for_writes_done(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Executor, class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientWriteReactor<Request, Executor>& reactor,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_writes_done();
        return reactor.wait_for_writes_done(static_cast<CompletionToken&&>(token));
    }

    /**
     * @brief (experimental) Signal writes done to a BasicClientBidiReactor
     *
     * Equivalent to performing `reactor.initiate_writes_done()` followed by `reactor.wait_for_writes_done(token)`
     *
     * @since 3.8.0
     */
    template <class Request, class Response, class Executor,
              class CompletionToken = detail::DefaultCompletionTokenT<Executor>>
    decltype(auto) operator()(agrpc::BasicClientBidiReactor<Request, Response, Executor>& reactor,
                              CompletionToken&& token = CompletionToken{}) const
    {
        reactor.initiate_writes_done();
        return reactor.wait_for_writes_done(static_cast<CompletionToken&&>(token));
    }
};
}  // namespace detail

/**
 * @brief (experimental) Signal writes-done to a streaming rpc
 *
 * @link detail::WritesDoneFn
 * Client-side function to signal writes-done to streaming rpcs.
 * @endlink
 *
 * @since 3.8.0
 */
inline constexpr detail::WritesDoneFn writes_done{};

AGRPC_NAMESPACE_END

#include <agrpc/detail/epilogue.hpp>

#endif  // AGRPC_AGRPC_WRITES_DONE_HPP
