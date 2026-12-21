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

#include <agrpc/client_callback.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <grpcpp/create_channel.h>

namespace asio = boost::asio;

/* [client-callback-main] */
using ExampleStub = class example::v1::Example::Stub::async;

asio::awaitable<void> unary(ExampleStub& stub)
{
    grpc::ClientContext context;
    example::v1::Request request;
    request.set_integer(42);
    example::v1::Response response;
    const grpc::Status& status = co_await agrpc::unary_call(&ExampleStub::Unary, &stub, context, request, response);
    if (!status.ok())
    {
        co_return;
    }
    // ...
}

int main()
{
    example::v1::Example::Stub stub{grpc::CreateChannel("localhost:50051", grpc::InsecureChannelCredentials())};
    asio::io_context io_context{1};
    asio::co_spawn(io_context, unary(*stub.async()), asio::detached);
    io_context.run();
}
/* [client-callback-main] */
