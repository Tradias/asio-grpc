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

#ifndef AGRPC_DETAIL_REF_COUNTED_REACTOR_HPP
#define AGRPC_DETAIL_REF_COUNTED_REACTOR_HPP

#include <agrpc/detail/forward.hpp>
#include <agrpc/detail/reactor_ptr.hpp>
#include <agrpc/detail/utility.hpp>
#include <grpcpp/support/status.h>

#include <atomic>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

namespace detail
{
template <class Reactor>
class RefCountedReactorBase : public Reactor
{
  private:
    friend detail::ReactorAccess;

    template <class>
    friend class agrpc::ReactorPtr;

    template <class>
    friend class detail::RefCountedServerReactor;

    template <class>
    friend class detail::RefCountedClientReactor;

    template <class>
    friend union detail::ServerReactorPromiseType;

    struct Guard
    {
        ~Guard() { self_.decrement_ref_count(); }

        RefCountedReactorBase& self_;
    };

    void increment_ref_count() noexcept { ++ref_count_; }

    void decrement_ref_count()
    {
        const auto count = --ref_count_;
        if (1 == count)
        {
            this->on_user_done();
        }
        else if (0 == count)
        {
            deallocate_(this);
        }
    }

    void set_deallocate_function(ReactorDeallocateFn<RefCountedReactorBase> fn) noexcept { deallocate_ = fn; }

    template <class... Args>
    void done(Args&&... args)
    {
        Guard g{*this};
        this->on_done(static_cast<Args&&>(args)...);
    }

    void maybe_finish(grpc::Status&& status) { this->on_maybe_finish(static_cast<grpc::Status&&>(status)); }

    std::atomic_size_t ref_count_{2};  // user + OnDone
    ReactorDeallocateFn<RefCountedReactorBase> deallocate_;
};

template <class Reactor>
class RefCountedServerReactor : public RefCountedReactorBase<Reactor>
{
  protected:
    RefCountedServerReactor() = default;

  private:
    friend detail::ReactorAccess;

    template <class, class, bool>
    friend class detail::CompressedPair;

    void OnDone() final { this->done(); }
};

template <class Reactor>
class RefCountedClientReactor : public RefCountedReactorBase<Reactor>
{
  protected:
    RefCountedClientReactor() = default;

  private:
    friend detail::ReactorAccess;

    template <class, class, bool>
    friend class detail::CompressedPair;

    void OnDone(const grpc::Status& status) final { this->done(status); }
};
}

AGRPC_NAMESPACE_END

#endif  // AGRPC_DETAIL_REF_COUNTED_REACTOR_HPP
