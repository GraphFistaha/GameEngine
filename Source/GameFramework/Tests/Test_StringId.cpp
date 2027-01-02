//=========================================
/// \file    Test_StringId.cpp
/// \brief   Checks interned identity and stable storage.
//=========================================
#include <array>
#include <barrier>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <Utility/StringId.hpp>

using GameFramework::StringId;

//--------------------------------------------
//
// Check stable ownership and hashing.
//
// 1. Intern temporary text and copy its identity.
// 2. Grow the table and verify borrowed text and hash lookups.
//
//--------------------------------------------
TEST_CASE("StringId owns stable case-sensitive names", "[StringId]")
{
  CHECK_FALSE(StringId{});
  CHECK(StringId{""} == StringId{});
  CHECK(StringId{}.GetString().empty());
  const StringId name{std::string{"Material"}};
  StringId copy = name;
  const StringId moved = std::move(copy);
  CHECK(moved == name);
  CHECK(moved.Hash() == name.Hash());
  CHECK(name != StringId{"material"});
  const std::string_view view = name.GetString();
  const std::unordered_map<StringId, int> values{{name, 7}};
  for (int i = 0; i < 4096; ++i)
  {
    static_cast<void>(StringId{std::to_string(i)});
  }
  CHECK(view == "Material");
  CHECK(view.data() == StringId{"Material"}.GetString().data());
  CHECK(values.at(StringId{"Material"}) == 7);
}

//--------------------------------------------
//
// Check concurrent publication.
//
// 1. Start several writers together.
// 2. Check shared identity and independent text after joining.
//
//--------------------------------------------
TEST_CASE("StringId publishes one identity across threads", "[StringId]")
{
  std::array<StringId, 8> shared;
  std::array<StringId, 8> distinct;
  std::barrier start{8};
  {
    std::vector<std::jthread> writers;
    for (std::size_t i = 0; i < shared.size(); ++i)
    {
      writers.emplace_back(
        [&, i]
        {
          start.arrive_and_wait();
          shared[i] = StringId{"Concurrent.Name"};
          distinct[i] = StringId{"Thread." + std::to_string(i)};
        });
    }
  }
  for (std::size_t i = 0; i < shared.size(); ++i)
  {
    CHECK(shared[i] == shared.front());
    CHECK(distinct[i].GetString() == "Thread." + std::to_string(i));
  }
}
