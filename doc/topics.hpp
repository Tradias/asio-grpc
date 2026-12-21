/**
 * @defgroup client_callback GRPC client using callback API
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
 * @defgroup server_callback GRPC server using callback API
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
 * @defgroup server_callback_coroutine GRPC server using coroutine API
 *
 * @brief C++20 coroutine helpers for gRPC's callback API

This API requires Boost.Cobalt and therefore only works with Boost.Asio (not standalone Asio).

Include `<agrpc/server_callback_coroutine.hpp>` to enable C++20 coroutines in gRPC services:

@snippet server_callback_20.cpp server-callback-coro-main
 */

/**
 * @defgroup callback_api_helper Callback API helper
 *
 * @brief Helpers for client and server callback reactors
 */

/**
 * @defgroup grpc_context GrpcContext: gRPC CompletionQueue wrapper
 *
 * @brief Execution context wrapping `grpc::CompletionQueue` and timers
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
