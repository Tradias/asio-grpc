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

#include "example/v1/example.grpc.pb.h"
#include "example/v1/example_ext.grpc.pb.h"
#include "helper.hpp"

#include <agrpc/server_callback_coroutine.hpp>
#include <boost/asio/as_tuple.hpp>
#include <boost/asio/bind_executor.hpp>
#include <boost/asio/co_composed.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/deferred.hpp>
#include <boost/asio/executor_work_guard.hpp>
#include <boost/asio/experimental/awaitable_operators.hpp>
#include <boost/asio/experimental/concurrent_channel.hpp>
#include <boost/asio/experimental/parallel_group.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/thread_pool.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <grpcpp/server.h>
#include <grpcpp/server_builder.h>

#include <atomic>
#include <functional>
#include <iostream>
#include <thread>

namespace asio = boost::asio;

template <class Signature, class Reactor, class Function, class... Args>
auto co_composed(Reactor& reactor, Function function, Args&&... args)
{
    return asio::async_initiate<const asio::deferred_t&, Signature>(asio::co_composed(function, reactor),
                                                                    asio::deferred, std::forward<Args>(args)...);
}

// Example showing some of the features of using asio-grpc's coroutines for gRPC callback API with Boost.Asio.

class ExampleService final : public example::v1::Example::CallbackService
{
  public:
    using executor_type = asio::io_context::executor_type;
    using BidiReactor = agrpc::ServerBidiReactor<example::v1::Request, example::v1::Response>;
    using Channel = asio::experimental::concurrent_channel<void(boost::system::error_code, example::v1::Request)>;

    ExampleService(executor_type executor, asio::thread_pool& thread_pool)
        : executor_(std::move(executor)), thread_pool_(thread_pool)
    {
    }

    executor_type get_executor() const noexcept { return executor_; }

    // begin-snippet: server-side-client-streaming-callback-coroutine

    // A simple client-streaming rpc handler using gRPC callback coroutines.

    // end-snippet
    grpc::ServerReadReactor<example::v1::Request>* ClientStreaming(grpc::CallbackServerContext*,
                                                                   example::v1::Response* response) override
    {
        // Optionally send initial metadata first.
        co_await agrpc::initiate_send_initial_metadata();
        if (!co_await agrpc::wait_for_send_initial_metadata)
        {
            // Connection lost
            co_return;
        }

        bool read_ok;
        do
        {
            example::v1::Request request;
            // Read from the client stream until the client has signaled `writes_done`.
            co_await agrpc::initiate_read(request);
            read_ok = co_await agrpc::wait_for_read;
        } while (read_ok);

        response->set_integer(42);
        co_await agrpc::initiate_finish(grpc::Status::OK);
    }

    // begin-snippet: server-side-server-streaming-callback-coroutine

    // A simple server-streaming rpc handler using gRPC callback coroutines.

    // end-snippet
    grpc::ServerWriteReactor<example::v1::Response>* ServerStreaming(grpc::CallbackServerContext*,
                                                                     const example::v1::Request* request) override
    {
        example::v1::Response response;
        response.set_integer(request->integer());
        while (true)
        {
            co_await agrpc::initiate_write(response);
            if (!co_await agrpc::wait_for_write || response.integer() <= 0)
            {
                break;
            }
            response.set_integer(response.integer() - 1);
        }
        co_await agrpc::initiate_finish(grpc::Status::OK);
    }

    // begin-snippet: server-side-bidirectional-streaming-callback-coroutine

    // The following bidirectional-streaming example shows how to dispatch requests to a thread_pool and write responses
    // back to the client.

    // end-snippet
    grpc::ServerBidiReactor<example::v1::Request, example::v1::Response>* BidirectionalStreaming(
        grpc::CallbackServerContext*) override
    {
        auto& reactor = co_await agrpc::get_reactor;

        // Maximum number of requests that are buffered by the channel to enable backpressure.
        static constexpr auto MAX_BUFFER_SIZE = 2;

        Channel channel{reactor.get_executor(), MAX_BUFFER_SIZE};

        constexpr auto reader = [](auto state, BidiReactor& reactor, Channel& channel) -> void
        {
            while (true)
            {
                example::v1::Request request;
                reactor.initiate_read(request);
                if (!co_await reactor.wait_for_read())
                {
                    // Client is done writing.
                    break;
                }
                // Send request to writer. The `max_buffer_size` of the channel acts as
                // backpressure.
                (void)co_await channel.async_send(boost::system::error_code{}, std::move(request), asio::as_tuple);
            }
            // Signal the writer to complete.
            channel.close();
            co_yield state.complete();
        };

        constexpr auto writer = [](auto state, BidiReactor& reactor, Channel& channel,
                                   asio::thread_pool& thread_pool) -> void
        {
            bool ok{true};
            while (ok)
            {
                const auto [ec, request] = co_await channel.async_receive(asio::as_tuple);
                if (ec)
                {
                    // Channel got closed by the reader.
                    break;
                }
                // In this example we switch to the thread_pool to compute the response.
                co_await asio::post(asio::bind_executor(thread_pool, asio::deferred));

                // Compute the response.
                example::v1::Response response;
                response.set_integer(request.integer() * 2);

                // initiate_write() / wait_for_write() is thread-safe so we can interact
                // with it from the thread_pool.
                reactor.initiate_write(response);
                ok = co_await reactor.wait_for_write();
            }
            co_yield state.complete(ok);
        };

        const auto [completion_order, ok] =
            co_await asio::experimental::make_parallel_group(
                co_composed<void()>(reactor, reader, std::ref(reactor), std::ref(channel)),
                co_composed<void(bool)>(reactor, writer, std::ref(reactor), std::ref(channel), std::ref(thread_pool_)))
                .async_wait(asio::experimental::wait_for_all(), asio::deferred);

        if (!ok)
        {
            // Client has disconnected or server is shutting down.
            co_return;
        }

        co_await agrpc::initiate_finish(grpc::Status::OK);
    }

  private:
    executor_type executor_;
    asio::thread_pool& thread_pool_;
};
// ---------------------------------------------------
//

class ExampleExtService final : public example::v1::ExampleExt::CallbackService
{
  public:
    using executor_type = asio::io_context::executor_type;

    ExampleExtService(executor_type executor, std::function<void()> shutdown)
        : executor_(std::move(executor)), shutdown_(std::move(shutdown))
    {
    }

    executor_type get_executor() const noexcept { return executor_; }

    // begin-snippet: server-side-notify-when-done-callback-coroutine

    // A server-streaming rpc handler that sends a message every 30s but completes immediately if the client cancels the
    // rpc.

    // end-snippet
    grpc::ServerWriteReactor<example::v1::Response>* ServerStreamingNotifyWhenDone(
        grpc::CallbackServerContext* context, const example::v1::Request* request) override
    {
        example::v1::Response response;
        response.set_integer(request->integer());
        co_await agrpc::initiate_write(response);
        if (!co_await agrpc::wait_for_write)
        {
            co_return;
        }

        auto& reactor = co_await agrpc::get_reactor;
        asio::steady_timer timer{reactor.get_executor(), std::chrono::seconds(30)};
        while (true)
        {
            const auto [completion_order, timer_ec, finish_ec, finish_ok] =
                co_await asio::experimental::make_parallel_group(timer.async_wait(), reactor.wait_for_finish())
                    .async_wait(asio::experimental::wait_for_one(), asio::deferred);
            if (completion_order[0] == 0)
            {
                // timer completed, send the next message to the client:
                response.set_integer(response.integer() + 1);
                reactor.initiate_write(response);
                if (!co_await agrpc::wait_for_write)
                {
                    co_return;
                }
                timer.expires_after(std::chrono::seconds(30));
            }
            else
            {
                abort_if_not(context->IsCancelled());
                std::cout << "ServerRPC: Server streaming notify_when_done was successfully cancelled\n";
                co_return;
            }
        }
    }

    // The SlowUnary endpoint is used by the client to demonstrate per-RPC step cancellation. See streaming-client.cpp.
    grpc::ServerUnaryReactor* SlowUnary(grpc::CallbackServerContext*, const example::v1::SlowRequest* request,
                                        google::protobuf::Empty*) override
    {
        auto& reactor = co_await agrpc::get_reactor;
        asio::steady_timer timer{reactor.get_executor()};
        timer.expires_after(std::chrono::milliseconds(request->delay()));
        co_await timer.async_wait();

        co_await agrpc::initiate_finish(grpc::Status::OK);
    }

    grpc::ServerUnaryReactor* Shutdown(grpc::CallbackServerContext*, const google::protobuf::Empty*,
                                       google::protobuf::Empty*) override
    {
        co_await agrpc::initiate_finish(grpc::Status::OK);
        if (co_await agrpc::wait_for_finish)
        {
            std::cout << "Received shutdown request from client\n";
            shutdown_();
        }
    }

  private:
    executor_type executor_;
    std::function<void()> shutdown_;
};

struct ServerShutdown
{
    ServerShutdown(grpc::Server& server, asio::io_context& io_context)
        : server_(server), signals_(io_context, SIGINT, SIGTERM), work_guard_(asio::make_work_guard(io_context))
    {
        signals_.async_wait(
            [&](auto&& ec, auto&&)
            {
                if (asio::error::operation_aborted != ec)
                {
                    shutdown();
                }
            });
    }

    void shutdown()
    {
        if (!is_shutdown_.exchange(true))
        {
            shutdown_thread_ = std::thread(
                [&]
                {
                    signals_.cancel();
                    server_.Shutdown();
                    work_guard_.reset();
                });
        }
    }

    ~ServerShutdown()
    {
        if (shutdown_thread_.joinable())
        {
            shutdown_thread_.join();
        }
        else
        {
            server_.Shutdown();
        }
    }

    grpc::Server& server_;
    asio::signal_set signals_;
    asio::executor_work_guard<asio::io_context::executor_type> work_guard_;
    std::atomic_bool is_shutdown_{};
    std::thread shutdown_thread_;
};

int main(int argc, const char** argv)
{
    const char* port = argc >= 2 ? argv[1] : "50051";
    const auto host = std::string("0.0.0.0:") + port;

    asio::io_context io_context{1};
    asio::thread_pool thread_pool{1};

    std::unique_ptr<grpc::Server> server;
    std::unique_ptr<ServerShutdown> server_shutdown;

    grpc::ServerBuilder builder;
    builder.AddListeningPort(host, grpc::InsecureServerCredentials());
    ExampleService service{io_context.get_executor(), thread_pool};
    builder.RegisterService(&service);
    ExampleExtService service_ext{io_context.get_executor(), [&]
                                  {
                                      server_shutdown->shutdown();
                                  }};
    builder.RegisterService(&service_ext);
    server = builder.BuildAndStart();
    abort_if_not(bool{server});

    server_shutdown = std::make_unique<ServerShutdown>(*server, io_context);

    io_context.run();
    std::cout << "Shutdown completed\n";
}