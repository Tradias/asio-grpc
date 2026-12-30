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

#include "test/v1/test.grpc.pb.h"
#include "utils/client_context.hpp"
#include "utils/doctest.hpp"
#include "utils/exception.hpp"
#include "utils/server_callback_test.hpp"

#include <agrpc/client_callback.hpp>
#include <agrpc/reactor_ptr.hpp>
#include <agrpc/read.hpp>
#include <agrpc/server_callback.hpp>
#include <agrpc/server_callback_coroutine.hpp>
#include <agrpc/write.hpp>
#include <boost/cobalt/join.hpp>
#include <boost/cobalt/promise.hpp>

AGRPC_TEST_DOCTEST_SUITE

using ServerCallbackTest = test::ServerCallbackTest;

TEST_CASE_FIXTURE(ServerCallbackTest, "Unary callback coroutine automatic cancellation")
{
    service.unary = [&](grpc::CallbackServerContext*, const Request*, Response*) -> grpc::ServerUnaryReactor*
    {
        auto e = co_await boost::cobalt::this_coro::executor;
        CHECK((std::is_same_v<asio::system_executor, decltype(e)>));
        co_await []() -> asio::awaitable<void>
        {
            co_return;
        }();
        CHECK(co_await []() -> asio::awaitable<bool>
              {
                  co_return true;
              }());
        server_done();
        co_return;
    };
    Request request;
    Response response;
    std::promise<grpc::Status> p;
    agrpc::unary_call(&test::v1::Test::Stub::async::Unary, *stub->async(), client_context, request, response,
                      [&](auto&& status)
                      {
                          p.set_value(status);
                      });
    CHECK_EQ(grpc::StatusCode::CANCELLED, p.get_future().get().error_code());
    wait_for_server_done();
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Unary callback coroutine TryCancel")
{
    std::promise<bool> finish_ok;
    asio::steady_timer timer{io_context};
    service.unary = [&](grpc::CallbackServerContext* context, const Request*, Response*) -> grpc::ServerUnaryReactor*
    {
        context->TryCancel();
        timer.expires_after(std::chrono::milliseconds(200));
        co_await timer.async_wait(boost::cobalt::use_op);
        finish_ok.set_value(co_await agrpc::wait_for_finish);
    };
    auto [status, response] = make_unary_request();
    CHECK_EQ(grpc::StatusCode::CANCELLED, status.error_code());
    CHECK_FALSE(finish_ok.get_future().get());
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Unary callback coroutine exception")
{
    service.unary = [&](grpc::CallbackServerContext*, const Request*, Response*) -> grpc::ServerUnaryReactor*
    {
        co_await agrpc::initiate_send_initial_metadata();
        co_await agrpc::wait_for_send_initial_metadata;
        throw test::Exception{};
    };
    auto [status, response] = make_unary_request();
    CHECK_EQ(grpc::StatusCode::INTERNAL, status.error_code());
    CHECK_EQ("Unhandled exception", status.error_message());
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Unary callback coroutine exception after finish")
{
    service.unary = [&](grpc::CallbackServerContext*, const Request*, Response*) -> grpc::ServerUnaryReactor*
    {
        co_await agrpc::initiate_send_initial_metadata();
        co_await agrpc::wait_for_send_initial_metadata;
        co_await agrpc::initiate_finish(grpc::Status::OK);
        throw test::Exception{};
    };
    auto [status, response] = make_unary_request();
    CHECK_EQ(grpc::StatusCode::OK, status.error_code());
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Unary callback coroutine finish successfully")
{
    bool use_wait_for_finish{};
    SUBCASE("wait_for_finish") { use_wait_for_finish = true; }
    SUBCASE("no wait_for_finish") {}
    std::promise<bool> finish_ok;
    service.unary = [&](grpc::CallbackServerContext*, const Request*, Response* response) -> grpc::ServerUnaryReactor*
    {
        response->set_integer(42);
        co_await agrpc::initiate_finish(grpc::Status::OK);
        if (use_wait_for_finish)
        {
            finish_ok.set_value(co_await agrpc::wait_for_finish);
        }
        else
        {
            finish_ok.set_value(true);
        }
    };
    auto [status, response] = make_unary_request();
    CHECK_EQ(grpc::StatusCode::OK, status.error_code());
    CHECK_EQ(42, response.integer());
    CHECK(finish_ok.get_future().get());
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Unary callback coroutine read/send_initial_metadata successfully")
{
    std::promise<bool> send_ok;
    service.unary = [&](grpc::CallbackServerContext* context, const Request*, Response*) -> grpc::ServerUnaryReactor*
    {
        context->AddInitialMetadata("test", test::to_string(context->client_metadata().find("test")->second));
        co_await agrpc::initiate_send_initial_metadata();
        bool ok = co_await agrpc::wait_for_send_initial_metadata;
        send_ok.set_value(ok);
        server_done();
    };
    auto rpc = agrpc::make_reactor<agrpc::ClientUnaryReactor>(io_context.get_executor());
    test::set_default_deadline(rpc->context());
    rpc->context().AddMetadata("test", "a");
    Request request;
    Response response;
    rpc->start(&test::v1::Test::Stub::async::Unary, *stub->async(), request, response);
    CHECK(rpc->wait_for_initial_metadata(asio::use_future).get());
    CHECK_EQ(0, rpc->context().GetServerInitialMetadata().find("test")->second.compare("a"));
    auto status = rpc->wait_for_finish(asio::use_future).get();
    CHECK_EQ(grpc::StatusCode::CANCELLED, status.error_code());
    CHECK(send_ok.get_future().get());
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Client-streaming callback coroutine")
{
    service.client_streaming = [&](grpc::CallbackServerContext*, Response*) -> grpc::ServerReadReactor<Request>*
    {
        auto& reactor = co_await agrpc::get_reactor;
        reactor.initiate_read(server_request);
        bool ok = co_await reactor.wait_for_read(asio::deferred);
        CHECK(ok);
        CHECK_EQ(1, server_request.integer());
        ok = co_await agrpc::read(reactor, server_request, asio::deferred);
        CHECK(ok);
        CHECK_EQ(2, server_request.integer());
        reactor.initiate_finish(grpc::Status::OK);
    };
    auto rpc = agrpc::make_reactor<agrpc::ClientWriteReactor<Request>>(io_context.get_executor());
    test::set_default_deadline(rpc->context());
    rpc->start(&test::v1::Test::Stub::async::ClientStreaming, *stub->async(), client_response);
    client_request.set_integer(1);
    rpc->initiate_write(client_request);
    CHECK(rpc->wait_for_write(asio::use_future).get());
    client_request.set_integer(2);
    CHECK(agrpc::write(*rpc, client_request, grpc::WriteOptions{}.set_last_message(), asio::use_future).get());
    auto status = rpc->wait_for_finish(asio::use_future).get();
    CHECK_EQ(grpc::StatusCode::OK, status.error_code());
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Client-streaming callback coroutine cancel after write")
{
    service.client_streaming = [&](grpc::CallbackServerContext*, Response*) -> grpc::ServerReadReactor<Request>*
    {
        co_await agrpc::initiate_read(server_request);
        bool ok = co_await agrpc::wait_for_read;
        server_done();
        CHECK(ok);
        CHECK_EQ(1, server_request.integer());
        ok = co_await agrpc::read(server_request);
        CHECK_FALSE(ok);
    };
    auto rpc = agrpc::make_reactor<agrpc::ClientWriteReactor<Request>>(io_context.get_executor());
    test::set_default_deadline(rpc->context());
    rpc->start(&test::v1::Test::Stub::async::ClientStreaming, *stub->async(), client_response);
    client_request.set_integer(1);
    rpc->initiate_write(client_request);
    CHECK(rpc->wait_for_write(asio::use_future).get());
    wait_for_server_done();
    rpc->context().TryCancel();
    rpc->initiate_write(client_request);
    CHECK_FALSE(rpc->wait_for_write(asio::use_future).get());
    auto status = rpc->wait_for_finish(asio::use_future).get();
    rpc->wait_for_finish(asio::use_future).get();
    CHECK_EQ(grpc::StatusCode::CANCELLED, status.error_code());
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Server-streaming callback coroutine")
{
    service.server_streaming = [&](grpc::CallbackServerContext*,
                                   const Request* request) -> grpc::ServerWriteReactor<Response>*
    {
        CHECK_EQ(10, request->integer());
        server_response.set_integer(1);
        co_await agrpc::initiate_write(server_response);
        CHECK(co_await agrpc::wait_for_write);
        server_response.set_integer(2);
        CHECK(co_await agrpc::write(server_response, grpc::WriteOptions{}.set_last_message()));
        co_await agrpc::initiate_finish(grpc::Status::OK);
    };
    auto rpc = agrpc::make_reactor<agrpc::ClientReadReactor<Response>>(io_context.get_executor());
    test::set_default_deadline(rpc->context());
    client_request.set_integer(10);
    rpc->start(&test::v1::Test::Stub::async::ServerStreaming, *stub->async(), client_request);
    rpc->initiate_read(client_response);
    CHECK(rpc->wait_for_read(asio::use_future).get());
    CHECK_EQ(1, client_response.integer());
    rpc->initiate_read(client_response);
    CHECK(rpc->wait_for_read(asio::use_future).get());
    CHECK_EQ(2, client_response.integer());
    rpc->initiate_read(client_response);
    CHECK_FALSE(rpc->wait_for_read(asio::use_future).get());
    rpc->initiate_read(client_response);
    CHECK_FALSE(rpc->wait_for_read(asio::use_future).get());
    auto status = rpc->wait_for_finish(asio::use_future).get();
    CHECK_EQ(grpc::StatusCode::OK, status.error_code());
}

template <class Executor, class Function>
auto co_composed(Executor executor, Function function)
{
    return asio::async_initiate<const asio::deferred_t&, void()>(asio::co_composed(function, executor), asio::deferred);
}

TEST_CASE_FIXTURE(ServerCallbackTest, "Bidi-streaming callback coroutine")
{
    bool use_boost_cobalt_join{};
    SUBCASE("asio_parallel_group") {}
    SUBCASE("boost_cobalt_join") { use_boost_cobalt_join = true; }
    service.bidirectional_streaming = [&](grpc::CallbackServerContext*) -> grpc::ServerBidiReactor<Request, Response>*
    {
        server_response.set_integer(1);
        co_await agrpc::initiate_write(server_response);
        co_await agrpc::initiate_read(server_request);

        if (use_boost_cobalt_join)
        {
            auto& reactor = co_await agrpc::get_reactor;
            boost::cobalt::this_thread::set_executor(io_context.get_executor());
            co_await boost::cobalt::join(
                [&]() -> boost::cobalt::promise<void>
                {
                    CHECK(co_await reactor.wait_for_write(boost::cobalt::use_op));
                    server_response.set_integer(2);
                    reactor.initiate_write(server_response);
                    CHECK(co_await reactor.wait_for_write(boost::cobalt::use_op));
                }(),
                [&]() -> boost::cobalt::promise<void>
                {
                    CHECK(co_await reactor.wait_for_read(boost::cobalt::use_op));
                    CHECK_EQ(10, server_request.integer());
                    reactor.initiate_read(server_request);
                    CHECK_FALSE(co_await reactor.wait_for_read(boost::cobalt::use_op));
                }());
        }
        else
        {
            auto& reactor = co_await agrpc::get_reactor;
            co_await asio::experimental::make_parallel_group(
                co_composed(io_context.get_executor(),
                            [&](auto state) -> void
                            {
                                CHECK(co_await reactor.wait_for_write());
                                server_response.set_integer(2);
                                reactor.initiate_write(server_response);
                                CHECK(co_await reactor.wait_for_write());
                                co_yield state.complete();
                            }),
                co_composed(io_context.get_executor(),
                            [&](auto state) -> void
                            {
                                CHECK(co_await reactor.wait_for_read());
                                CHECK_EQ(10, server_request.integer());
                                reactor.initiate_read(server_request);
                                CHECK_FALSE(co_await reactor.wait_for_read());
                                co_yield state.complete();
                            }))
                .async_wait(asio::experimental::wait_for_all(), asio::deferred);
        }

        co_await agrpc::initiate_finish(grpc::Status::OK);
    };
    auto rpc = agrpc::make_reactor<agrpc::ClientBidiReactor<Request, Response>>(io_context.get_executor());
    test::set_default_deadline(rpc->context());
    rpc->start(&test::v1::Test::Stub::async::BidirectionalStreaming, *stub->async());
    rpc->initiate_read(client_response);
    client_request.set_integer(10);
    rpc->initiate_write(client_request);
    CHECK(rpc->wait_for_read(asio::use_future).get());
    CHECK_EQ(1, client_response.integer());
    rpc->initiate_read(client_response);
    CHECK(rpc->wait_for_read(asio::use_future).get());
    CHECK_EQ(2, client_response.integer());
    rpc->initiate_read(client_response);
    CHECK(rpc->wait_for_write(asio::use_future).get());
    rpc->initiate_writes_done();
    CHECK_FALSE(rpc->wait_for_read(asio::use_future).get());
    CHECK(rpc->wait_for_writes_done(asio::use_future).get());
    auto status = rpc->wait_for_finish(asio::use_future).get();
    CHECK_EQ(grpc::StatusCode::OK, status.error_code());
}