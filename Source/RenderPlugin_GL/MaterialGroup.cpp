//=========================================
/// \file MaterialGroup.cpp
/// \brief Assigns distinct material groups across rendering contexts.
//=========================================
#include "MaterialGroup.hpp"

#include <atomic>
#include <exception>
#include <limits>

namespace RenderPluginGL
{
//--------------------------------------------
//
// Reserve identifiers without publishing any other pipeline state.
//
//--------------------------------------------
MaterialGroup AcquireMaterialGroup() noexcept
{
  static std::atomic<uint64_t> group{0};
  const uint64_t next = group.fetch_add(1, std::memory_order_relaxed);
  if (next > std::numeric_limits<MaterialGroup>::max())
  {
    std::terminate();
  }
  return static_cast<MaterialGroup>(next);
}
} // namespace RenderPluginGL
