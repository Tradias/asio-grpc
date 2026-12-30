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

#include "utils/doctest.hpp"
#include "utils/grpc_client_server_test.hpp"
#include "utils/time.hpp"

#include <agrpc/detail/algorithm.hpp>
#include <agrpc/notify_on_state_change.hpp>

AGRPC_TEST_DOCTEST_SUITE

TEST_CASE("constexpr algorithm: search")
{
    std::string_view text{"find this needle in the haystack"};
    std::string_view needle{"needle"};
    CHECK_EQ(std::search(text.begin(), text.end(), needle.begin(), needle.end()),
             agrpc::detail::search(text.begin(), text.end(), needle.begin(), needle.end()));
}

TEST_CASE("constexpr algorithm: find")
{
    std::string_view text{"find this needle in the haystack"};
    CHECK_EQ(std::find(text.begin(), text.end(), 'y'), agrpc::detail::find(text.begin(), text.end(), 'y'));
}

TEST_CASE("constexpr algorithm: copy")
{
    std::string_view text{"find this needle in the haystack"};
    std::string out(text.size(), '\0');
    const auto copy = agrpc::detail::copy(text.begin(), text.end(), out.begin());
    CHECK_EQ(text, out);
    CHECK_EQ(std::copy(text.begin(), text.end(), out.begin()), copy);
}

TEST_CASE("constexpr algorithm: move")
{
    std::vector<std::unique_ptr<int>> vector;
    vector.emplace_back(std::make_unique<int>(1));
    vector.emplace_back(std::make_unique<int>(2));
    const auto move = agrpc::detail::move(vector.begin(), vector.begin() + 1, vector.begin() + 1);
    CHECK_EQ(vector.end(), move);
    CHECK_EQ(nullptr, vector.front());
    CHECK_EQ(1, *vector.back());
}

TEST_CASE("constexpr algorithm: replace_sequence_with_value")
{
    std::string text{"find this needle in the haystack"};
    std::string_view needle{"needle"};
    const auto new_end = agrpc::detail::replace_sequence_with_value(text.begin(), text.end(), needle, 'x');
    std::string result(text.begin(), new_end);
    CHECK_EQ("find this x in the haystack", result);
}

TEST_CASE_FIXTURE(test::GrpcClientServerTest, "agrpc::notify_on_state_change")
{
    bool actual_ok{false};
    bool expected_ok{true};
    auto deadline = test::five_seconds_from_now();
    grpc_connectivity_state state{};
    SUBCASE("success") { state = channel->GetState(true); }
    SUBCASE("deadline expires")
    {
        actual_ok = true;
        expected_ok = false;
        deadline = test::now();
        state = channel->GetState(false);
    }
    const auto callback = [&](bool ok)
    {
        actual_ok = ok;
    };
    agrpc::notify_on_state_change(grpc_context, *channel, state, deadline, callback);
    grpc_context.run();
    CHECK_EQ(expected_ok, actual_ok);
}
