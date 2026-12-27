//=========================================
/// \file Test_MaterialGroup.cpp
/// \brief Checks uniqueness of renderer-wide material groups.
//=========================================
#include <algorithm>
#include <array>
#include <thread>

#include <catch2/catch_test_macros.hpp>
#include <MaterialGroup.hpp>

using namespace RenderPluginGL;

//--------------------------------------------
//
// Allocates distinct material groups across concurrent callers.
//
// 1. Acquire two identifiers in sequence and expect consecutive values.
// 2. Acquire 1,024 identifiers across four threads writing disjoint ranges.
// 3. Sort the results and verify that each identifier occurs exactly once.
//
//--------------------------------------------
TEST_CASE("Material groups are unique across callers", "[OpenGL][MaterialGroup]")
{
  const MaterialGroup first = AcquireMaterialGroup();
  CHECK(AcquireMaterialGroup() == first + 1);

  std::array<MaterialGroup, 1024> groups{};
  {
    std::array<std::jthread, 4> workers;
    constexpr size_t chunk = groups.size() / workers.size();
    for (size_t i = 0; i < workers.size(); ++i)
    {
      workers[i] =
        std::jthread([&groups, i]()
                     { std::generate_n(groups.begin() + i * chunk, chunk, AcquireMaterialGroup); });
    }
  }
  std::ranges::sort(groups);
  CHECK(groups.front() == first + 2);
  CHECK(groups.back() == first + 1 + groups.size());
  CHECK(std::ranges::adjacent_find(groups) == groups.end());
}
