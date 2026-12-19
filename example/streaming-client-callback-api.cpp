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
#include "rethrow_first_arg.hpp"

#include <agrpc/client_callback.hpp>
#include <agrpc/reactor_ptr.hpp>
#include <agrpc/read.hpp>
#include <agrpc/write.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/deferred.hpp>
#include <boost/asio/experimental/awaitable_operators.hpp>
#include <boost/asio/experimental/parallel_group.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <grpcpp/client_context.h>
#include <grpcpp/create_channel.h>

#include <iostream>

namespace asio = boost::asio;

using ExampleStub = example::v1::Example::Stub;
using ExampleExtStub = example::v1::ExampleExt::Stub;

// Example showing some of the features of the client-side callback API of asio-grpc with Boost.Asio.

// begin-snippet: client-side-client-rpc-streaming-callback

// A simple client-streaming request using gRPC callback API with coroutines.

// end-snippet
asio::awaitable<void> make_client_streaming_request(asio::io_context& io_context, ExampleStub& stub)
{
    auto rpc = agrpc::make_reactor<agrpc::ClientWriteReactor<example::v1::Request>>(io_context.get_executor());
    rpc->context().set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));

    example::v1::Response response;
    rpc->start(&ExampleStub::async::ClientStreaming, stub.async(), response);

    // Optionally read initial metadata first.
    const bool wait_ok = co_await rpc->wait_for_initial_metadata();

    // Send a message.
    example::v1::Request request;
    const bool write_ok = co_await agrpc::write(*rpc, request);

    // Signal that the client is done writing.
    rpc->initiate_writes_done();
    const bool writes_done_ok = co_await rpc->wait_for_writes_done();
    abort_if_not(writes_done_ok);

    // Wait for the server to receive all our messages and obtain the server's response + status.
    const grpc::Status status = co_await rpc->wait_for_finish();
    abort_if_not(status.ok());

    std::cout << "ClientCallback: Client streaming completed. Response: " << response.integer() << '\n';

    silence_unused(wait_ok, write_ok);
}
// ---------------------------------------------------
//

// begin-snippet: client-rpc-server-streaming-callback

// A simple server-streaming request using gRPC callback API with coroutines.

// end-snippet
asio::awaitable<void> make_server_streaming_request(asio::io_context& io_context, ExampleStub& stub)
{
    auto rpc = agrpc::make_reactor<agrpc::ClientReadReactor<example::v1::Response>>(io_context.get_executor());
    rpc->context().set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));

    example::v1::Request request;
    request.set_integer(5);
    rpc->start(&ExampleStub::async::ServerStreaming, stub.async(), request);

    example::v1::Response response;

    while (co_await agrpc::read(*rpc, response))
    {
        std::cout << "ClientCallback: Server streaming: " << response.integer() << "\n";
    }

    const grpc::Status status = co_await rpc->wait_for_finish();
    abort_if_not(status.ok());

    std::cout << "ClientCallback: Server streaming completed\n";
}
// ---------------------------------------------------
//

// A server-streaming request that is cancelled.
asio::awaitable<void> make_server_streaming_notify_when_done_request(asio::io_context& io_context, ExampleExtStub& stub)
{
    auto rpc = agrpc::make_reactor<agrpc::ClientReadReactor<example::v1::Response>>(io_context.get_executor());
    rpc->context().set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));

    example::v1::Request request;
    request.set_integer(1);
    rpc->start(&ExampleExtStub::async::ServerStreamingNotifyWhenDone, stub.async(), request);

    example::v1::Response response;
    co_await agrpc::read(*rpc, response);

    rpc->context().TryCancel();

    const grpc::Status status = co_await rpc->wait_for_finish();
    abort_if_not(grpc::StatusCode::CANCELLED == status.error_code());

    std::cout << "ClientCallback: Server streaming notify_when_done completed\n";
}
// ---------------------------------------------------
//

// begin-snippet: client-rpc-bidirectional-streaming-callback

// A bidirectional-streaming request that simply sends the response from the server back to it using gRPC callback API.

// end-snippet
asio::awaitable<void> make_bidirectional_streaming_request(asio::io_context& io_context, ExampleStub& stub)
{
    auto rpc = agrpc::make_reactor<agrpc::ClientBidiReactor<example::v1::Request, example::v1::Response>>(
        io_context.get_executor());
    rpc->context().set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));

    rpc->start(&ExampleStub::async::BidirectionalStreaming, stub.async());

    // Perform a request/response ping-pong.
    example::v1::Request request;
    request.set_integer(1);
    example::v1::Response response;

    // Reads and writes can be performed simultaneously.
    using namespace asio::experimental::awaitable_operators;
    auto [read_ok, write_ok] =
        co_await (agrpc::read(*rpc, response, asio::use_awaitable) && agrpc::write(*rpc, request, asio::use_awaitable));

    int count{};
    while (read_ok && write_ok && count < 10)
    {
        std::cout << "ClientCallback: Bidirectional streaming: " << response.integer() << '\n';
        request.set_integer(response.integer());
        ++count;
        std::tie(read_ok, write_ok) = co_await (agrpc::read(*rpc, response, asio::use_awaitable) &&
                                                agrpc::write(*rpc, request, asio::use_awaitable));
    }

    rpc->initiate_writes_done();
    const bool writes_done_ok = co_await rpc->wait_for_writes_done();
    abort_if_not(writes_done_ok);

    const grpc::Status status = co_await rpc->wait_for_finish();
    abort_if_not(status.ok());
}
// ---------------------------------------------------
//

// begin-snippet: client-side-run-with-deadline-callback

// A unary request with a per-RPC step timeout using gRPC callback API.
// For unary RPCs, `grpc::ClientContext::set_deadline` should be preferred.

// end-snippet
asio::awaitable<void> make_and_cancel_unary_request(asio::io_context& io_context, ExampleExtStub& stub)
{
    grpc::ClientContext client_context;
    client_context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));

    example::v1::SlowRequest request;
    request.set_delay(2000);  // tell server to delay response by 2000ms
    google::protobuf::Empty response;

    const auto not_to_exceed = std::chrono::steady_clock::now() + std::chrono::milliseconds(1900);

    asio::steady_timer timer{io_context, std::chrono::milliseconds(100)};
    const auto result = co_await asio::experimental::make_parallel_group(
                            agrpc::unary_call(&ExampleExtStub::async::SlowUnary, stub.async(), client_context, request,
                                              response, asio::deferred),
                            timer.async_wait(asio::deferred))
                            .async_wait(asio::experimental::wait_for_one(), asio::use_awaitable);

    abort_if_not(grpc::StatusCode::CANCELLED == std::get<1>(result).error_code());
    abort_if_not(std::chrono::steady_clock::now() < not_to_exceed);
}
// ---------------------------------------------------
//

// The Shutdown endpoint is used by unit tests.
asio::awaitable<void> make_shutdown_request(ExampleExtStub& stub)
{
    grpc::ClientContext client_context;
    client_context.set_deadline(std::chrono::system_clock::now() + std::chrono::seconds(5));

    google::protobuf::Empty response;
    const grpc::Status status = co_await agrpc::unary_call(&ExampleExtStub::async::Shutdown, stub.async(),
                                                           client_context, {}, response, asio::use_awaitable);

    if (status.ok())
    {
        std::cout << "ClientCallback: Successfully send shutdown request to server\n";
    }
    else
    {
        std::cout << "ClientCallback: Failed to send shutdown request to server: " << status.error_message() << '\n';
    }
    abort_if_not(status.ok());
}
// ---------------------------------------------------
//

int main(int argc, const char** argv)
{
    const char* port = argc >= 2 ? argv[1] : "50051";
    const auto host = std::string("localhost:") + port;

    const auto channel = grpc::CreateChannel(host, grpc::InsecureChannelCredentials());
    ExampleStub stub{channel};
    ExampleExtStub stub_ext{channel};
    asio::io_context io_context{1};

    asio::co_spawn(
        io_context,
        [&]() -> asio::awaitable<void>
        {
            co_await make_client_streaming_request(io_context, stub);
            co_await make_server_streaming_request(io_context, stub);
            co_await make_server_streaming_notify_when_done_request(io_context, stub_ext);
            co_await make_bidirectional_streaming_request(io_context, stub);
            co_await make_and_cancel_unary_request(io_context, stub_ext);
            co_await make_shutdown_request(stub_ext);
        },
        example::RethrowFirstArg{});

    io_context.run();
}