//=========================================
/// \file MaterialGroup.hpp
/// \brief Renderer-wide pipeline identifiers.
//=========================================
#pragma once

#include <cstdint>

namespace RenderPluginGL
{
/// Unique pipeline identity during the renderer plugin lifetime.
using MaterialGroup = uint32_t;

/// Reserves a fresh identity, terminating on exhaustion.
MaterialGroup AcquireMaterialGroup() noexcept;
} // namespace RenderPluginGL
