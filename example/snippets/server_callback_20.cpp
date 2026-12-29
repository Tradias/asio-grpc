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

#include <agrpc/reactor_ptr.hpp>
#include <agrpc/read.hpp>
#include <agrpc/server_callback.hpp>
#include <boost/asio/io_context.hpp>

namespace asio = boost::asio;

/* [server-callback-coro-main] */
#include <agrpc/server_callback_coroutine.hpp>
#include <grpcpp/server_builder.h>

struct ExampleService final : example::v1::Example::CallbackService
{
    grpc::ServerReadReactor<example::v1::Request>* ClientStreaming(grpc::CallbackServerContext*,
                                                                   example::v1::Response* response) override
    {
        example::v1::Request request;
        while (co_await agrpc::read(request))
        {
            response->set_integer(response->integer() + request.integer());
        }
        co_await agrpc::initiate_finish(grpc::Status::OK);
    }

    // If provided, get_executor will be use to construct underlying reactors, otherwise asio::system_executor:
    // using executor_type = asio::io_context::executor_type;
    // executor_type get_executor();
};

int main()
{
    ExampleService example_service;
    std::unique_ptr<grpc::Server> server;
    {
        grpc::ServerBuilder builder;
        builder.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
        builder.RegisterService(&example_service);
        server = builder.BuildAndStart();
        if (!server)
        {
            return 1;
        }
    }
    server->Wait();
}
/* [server-callback-coro-main] */

struct ExampleService1 final : example::v1::Example::CallbackService
{
    /* [server-rpc-unary-callback-coroutine] */
    grpc::ServerUnaryReactor* Unary(grpc::CallbackServerContext*, const example::v1::Request*,
                                    example::v1::Response* response) override
    {
        agrpc::ServerUnaryReactor& reactor = co_await agrpc::get_reactor;
        response->set_integer(42);
        reactor.initiate_finish(grpc::Status::OK);
        const bool ok = co_await reactor.wait_for_finish();
        if (!ok)
        {
            // client disconnected before receiving response
        }
    }
    /* [server-rpc-unary-callback-coroutine] */

    /* [server-rpc-client-streaming-callback-coroutine] */
    grpc::ServerReadReactor<example::v1::Request>* ClientStreaming(grpc::CallbackServerContext*,
                                                                   example::v1::Response* response) override
    {
        example::v1::Request request;
        co_await agrpc::initiate_read(request);
        while (co_await agrpc::wait_for_read)
        {
            response->set_integer(response->integer() + request.integer());
            co_await agrpc::initiate_read(request);
        }
        co_await agrpc::initiate_finish(grpc::Status::OK);
    }
    /* [server-rpc-client-streaming-callback-coroutine] */
};

struct ExampleService2 final : example::v1::Example::CallbackService
{
    /* [server-rpc-client-streaming-callback-coroutine-short] */
    grpc::ServerReadReactor<example::v1::Request>* ClientStreaming(grpc::CallbackServerContext*,
                                                                   example::v1::Response* response) override
    {
        example::v1::Request request;
        while (co_await agrpc::read(request))
        {
            response->set_integer(response->integer() + request.integer());
        }
        co_await agrpc::initiate_finish(grpc::Status::OK);
    }
    /* [server-rpc-client-streaming-callback-coroutine-short] */
};

void server_main()
{
    // begin-snippet: hello-world
    struct ExampleService final : example::v1::Example::CallbackService
    {
        grpc::ServerReadReactor<example::v1::Request>* ClientStreaming(grpc::CallbackServerContext*,
                                                                       example::v1::Response* response) override
        {
            example::v1::Request request;
            while (co_await agrpc::read(request))
            {
                response->set_integer(response->integer() + request.integer());
            }
            co_await agrpc::initiate_finish(grpc::Status::OK);
        }
    };

    ExampleService service;
    std::unique_ptr<grpc::Server> server;
    grpc::ServerBuilder builder;
    builder.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    server = builder.BuildAndStart();
    server->Wait();
    // end-snippet
}