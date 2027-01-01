/**
 * @defgroup client_callback GRPC client using gRPC's callback API
 *
 * @brief Reactors for implementing clients using gRPC's callback API

Create a stub and perform rpcs. `asio::io_context` can be used to implement them as coroutines:

@snippet client_callback_20.cpp client-callback-main

See different rpc types:

- Unary: agrpc::BasicClientUnaryReactor
- Client-streaming: agrpc::BasicClientWriteReactor
- Server-streaming: agrpc::BasicClientReadReactor
- Bidirectional: agrpc::BasicClientBidiReactor
 */

/**
 * @defgroup server_callback GRPC server using gRPC's callback API
 *
 * @brief Reactors for implementing servers using gRPC's callback API

Start by creating a service that inherits from the generated callback service:

@snippet server_callback.cpp server-callback-main

Then implement the rpcs:

- Unary: agrpc::BasicServerUnaryReactor
- Client-streaming: agrpc::BasicServerReadReactor
- Server-streaming: agrpc::BasicServerWriteReactor
- Bidirectional: agrpc::BasicServerBidiReactor
 */

/**
 * @defgroup server_callback_coroutine GRPC server using coroutines
 *
 * @brief C++20 coroutine helpers for gRPC's callback API

This API requires either stdexec/libunifex or Boost.Cobalt + Boost.Asio.

Include `<agrpc/server_callback_coroutine.hpp>` to enable C++20 coroutines in gRPC services:

@snippet server_callback_20.cpp server-callback-coro-main
 */

/**
 * @defgroup callback_api_helper GRPC callback API helper
 *
 * @brief Helpers for client and server callback reactors
 */

/**
 * @defgroup grpc_context GrpcContext: gRPC CompletionQueue wrapper
 *
 * @brief Execution context wrapping `grpc::CompletionQueue` and timers

The main workhorses of this library are the agrpc::GrpcContext and its `executor_type` - agrpc::GrpcExecutor.

The agrpc::GrpcContext implements
[asio::execution_context](https://www.boost.org/doc/libs/1_93_0/doc/html/boost_asio/reference/execution_context.html)
and can be used as an argument to Asio functions that expect an `ExecutionContext` like
[asio::spawn](https://www.boost.org/doc/libs/1_93_0/doc/html/boost_asio/reference/co_spawn.html).

Likewise, the agrpc::GrpcExecutor satisfies the [Executor and Networking
TS](https://www.boost.org/doc/libs/1_93_0/doc/html/boost_asio/reference/Executor1.html#boost_asio.reference.Executor1.standard_executors)
and [Scheduler](https://github.com/facebookexperimental/libunifex/blob/main/doc/concepts.md#scheduler) requirements and
can therefore be used in places where Asio/libunifex expects an `Executor` or `Scheduler`.

The API for RPCs is modeled after the asynchronous, tag-based API of gRPC. As an example, the equivalent for
`grpc::ClientAsyncReader<helloworld::HelloReply>.Read(helloworld::HelloReply*, void*)` would be
`agrpc::ClientRPC.read(helloworld::HelloReply&, CompletionToken)`. Instead of the `void*` tag in the gRPC API the
functions in this library expect a
[CompletionToken](https://www.boost.org/doc/libs/1_93_0/doc/html/boost_asio/reference/asynchronous_operations.html#boost_asio.reference.asynchronous_operations.completion_tokens_and_handlers).
 */

/**
 * @defgroup client_rpc GRPC client using GrpcContext
 *
 * @brief Client-side RPC I/O object for `GrpcContext`

Start by creating a GrpcContext, for example a single-threaded one:

@snippet client.cpp client-main-cheat-sheet

Then perform rpcs:

- Unary: agrpc::ClientRPC<PrepareAsyncUnary,Executor>
- Client-streaming: agrpc::ClientRPC<PrepareAsyncClientStreaming,Executor>
- Server-streaming: agrpc::ClientRPC<PrepareAsyncServerStreaming,Executor>
- Bidirectional: agrpc::ClientRPC<PrepareAsyncBidiStreaming,Executor>
- Generic unary: agrpc::ClientRPC<agrpc::ClientRPCType::GENERIC_UNARY,Executor>
- Generic streaming: agrpc::ClientRPC<agrpc::ClientRPCType::GENERIC_STREAMING,Executor>
 */

/**
 * @defgroup server_rpc GRPC server using GrpcContext
 *
 * @brief Server-side RPC I/O object and registration functions for `GrpcContext`

Start by creating a server with GrpcContext, for example a single-threaded one:

@snippet server.cpp server-main-cheat-sheet

Then register rpc handlers:

- Unary: agrpc::ServerRPC<RequestUnary,TraitsT,Executor>
- Client-streaming: agrpc::ServerRPC<RequestClientStreaming,TraitsT,Executor>
- Server-streaming: agrpc::ServerRPC<RequestServerStreaming,TraitsT,Executor>
- Bidirectional: agrpc::ServerRPC<RequestBidiStreaming,TraitsT,Executor>
- Generic: agrpc::ServerRPC<agrpc::ServerRPCType::GENERIC,TraitsT,Executor>
 */

/**
 * @defgroup use_sender Sender/receiver support
 *
 * @brief Utilities for libunifex / stdexec sender/receiver integration

See agrpc::UseSender
 */

/**
 * @defgroup health_check_service Health check service
 *
 * @brief `grpc::CompletionQueue`-based implementation of `grpc::HealthCheckServiceInterface`

See agrpc::HealthCheckService
 */

/**
 * @defgroup using_asio_io_context Using asio::io_context
 *
 * @include{doc} using_asio_io_context.md
 */

/**
 * @defgroup cmake_protobuf_generate CMake asio_grpc_protobuf_generate
 *
 * @include{doc} cmake_protobuf_generate.md
 */

/**
 * @defgroup v3_migration_guide V3 migration guide
 *
 * @include{doc} v3_migration.md
 */
