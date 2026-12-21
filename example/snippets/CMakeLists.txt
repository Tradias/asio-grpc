# Copyright 2026 Dennis Hezel
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

function(asio_grpc_add_documentation _asio_grpc_name)
    add_library(${_asio_grpc_name} OBJECT)

    target_sources(${_asio_grpc_name} PRIVATE ${ARGN})

    set_source_files_properties(${ARGN} PROPERTIES SKIP_UNITY_BUILD_INCLUSION on)

    target_link_libraries(${_asio_grpc_name} PRIVATE asio-grpc-example-helper asio-grpc-example-protos-cpp20
                                                     asio-grpc-compile-options-cpp20)
endfunction()

if(ASIO_GRPC_BOOST_ASIO_HAS_CO_AWAIT AND ASIO_GRPC_ENABLE_CPP20_TESTS_AND_EXAMPLES)
    asio_grpc_add_documentation(
        asio-grpc-documentation-boost-asio
        "alarm.cpp"
        "client.cpp"
        "client_callback.cpp"
        "client_callback_20.cpp"
        "client_rpc.cpp"
        "server.cpp"
        "server_callback.cpp"
        "server_rpc.cpp"
        "io_context.cpp")
    if(ASIO_GRPC_TEST_CALLBACK_API_CPP20)
        target_sources(asio-grpc-documentation-boost-asio PRIVATE "server_callback_20.cpp")
    endif()

    target_link_libraries(asio-grpc-documentation-boost-asio PRIVATE asio-grpc::asio-grpc)

    asio_grpc_add_documentation(asio-grpc-documentation-unifex "unifex_client.cpp" "unifex_server.cpp")
    target_link_libraries(asio-grpc-documentation-unifex PRIVATE asio-grpc::asio-grpc-unifex)
endif()
