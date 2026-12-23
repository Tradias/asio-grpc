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

#ifndef AGRPC_DETAIL_FORWARD_HPP
#define AGRPC_DETAIL_FORWARD_HPP

#include <agrpc/detail/grpc_executor_options.hpp>

#include <memory>

#include <agrpc/detail/config.hpp>

AGRPC_NAMESPACE_BEGIN()

template <class Allocator = std::allocator<void>, std::uint32_t Options = detail::GrpcExecutorOptions::DEFAULT>
class BasicGrpcExecutor;

class GrpcContext;

class HealthCheckService;

template <class Executor>
class BasicGrpcStream;

template <class Executor>
class BasicAlarm;

struct UseSender;

/**
 * @brief Primary ClientRPC template
 *
 * This is the main entrypoint for implementing asynchronous gRPC clients.
 *
 * @see
 * @c agrpc::ClientRPC<PrepareAsyncUnary,Executor> <br>
 * @c agrpc::ClientRPC<agrpc::ClientRPCType::GENERIC_UNARY,Executor> <br>
 * @c agrpc::ClientRPC<PrepareAsyncClientStreaming,Executor> <br>
 * @c agrpc::ClientRPC<PrepareAsyncServerStreaming,Executor> <br>
 * @c agrpc::ClientRPC<PrepareAsyncBidiStreaming,Executor> <br>
 * @c agrpc::ClientRPC<agrpc::ClientRPCType::GENERIC_STREAMING,Executor> <br>
 *
 * @since 2.6.0
 * @ingroup client_rpc
 */
template <auto PrepareAsync, class Executor = agrpc::BasicGrpcExecutor<>>
class ClientRPC;

struct DefaultServerRPCTraits;

/**
 * @brief Primary ServerRPC template
 *
 * This is the main entrypoint for implementing asynchronous gRPC servers.
 *
 * @see
 * @c agrpc::ServerRPC<RequestUnary,TraitsT,Executor> <br>
 * @c agrpc::ServerRPC<RequestClientStreaming,TraitsT,Executor> <br>
 * @c agrpc::ServerRPC<RequestServerStreaming,TraitsT,Executor> <br>
 * @c agrpc::ServerRPC<RequestBidiStreaming,TraitsT,Executor> <br>
 * @c agrpc::ServerRPC<agrpc::ServerRPCType::GENERIC,TraitsT,Executor> <br>
 *
 * @since 2.7.0
 * @ingroup server_rpc
 */
template <auto RequestRPC, class Traits = agrpc::DefaultServerRPCTraits, class Executor = agrpc::BasicGrpcExecutor<>>
class ServerRPC;

template <class ServerRPCT>
class ServerRPCPtr;

template <class Signature, class Executor = agrpc::BasicGrpcExecutor<>>
class Waiter;

template <class Executor>
class BasicServerUnaryReactor;

template <class Request, class Executor>
class BasicServerReadReactor;

template <class Response, class Executor>
class BasicServerWriteReactor;

template <class Request, class Response, class Executor>
class BasicServerBidiReactor;

template <class Executor>
class BasicClientUnaryReactor;

template <class Request, class Executor>
class BasicClientWriteReactor;

template <class Response, class Executor>
class BasicClientReadReactor;

template <class Request, class Response, class Executor>
class BasicClientBidiReactor;

template <class Reactor>
class ReactorPtr;

namespace detail
{
template <class Item>
class IntrusiveQueue;

template <class Item>
class AtomicIntrusiveQueue;

struct BasicSenderAccess;

struct HealthCheckServiceData;

class HealthCheckWatcher;

class HealthCheckChecker;

template <class Derived, class Response>
class ServerWriteReactor;

template <class Executor>
struct MoveAlarmSenderImplementation;

template <auto PrepareAsync, class Executor>
class ClientRPCServerStreamingBase;

template <class Responder, class Executor>
class ClientRPCBidiStreamingBase;

template <class Responder, class Traits, class Executor>
class ServerRPCBidiStreamingBase;

struct ClientRPCContextBaseAccess;

struct ServerRPCContextBaseAccess;

struct RPCExecutorBaseAccess;

template <class Responder, class Executor>
class ClientRPCBase;

template <auto, class>
class ClientRPCUnaryBase;

template <bool IsNotifyWhenDone, class Responder, class Executor>
class ServerRPCNotifyWhenDoneMixin;

class NotifyWhenDoneEvent;

template <class ServerRPC, class RPCHandler, class CompletionHandler>
struct RegisterCallbackRPCHandlerOperation;

template <class... Args>
class ManualResetEventTupleStorage;

template <class Signature, template <class...> class Storage>
class BasicManualResetEvent;

template <class Signature>
using ManualResetEvent = BasicManualResetEvent<Signature, ManualResetEventTupleStorage>;

template <class Signature>
class ManualResetEventBase;

template <class Signature>
struct ManualResetEventOperationBase;

template <class Signature, class Receiver>
struct ManualResetEventOperation;

template <class Signature, template <class...> class Storage, class Receiver>
class ManualResetEventOperationState;

struct ReactorAccess;

template <class T, class Allocator>
class ReactorPtrAllocation;

template <class Executor>
class ReactorExecutorBase;

template <class Reactor>
class RefCountedReactorBase;

template <class Executor>
class RefCountedServerReactor;

template <class Executor>
class RefCountedClientReactor;

template <class Reactor>
union ServerReactorPromiseType;

template <class Request>
struct ReadArg;

template <class Request>
struct WriteArg;
}

AGRPC_NAMESPACE_END

#endif  // AGRPC_DETAIL_FORWARD_HPP
