//=========================================
/// \file    TextureId.hpp
/// \brief   Device-local texture identifiers and shader payloads.
//=========================================
#pragma once

#include <array>
#include <cstdint>

namespace RenderPluginGL
{
/// A palette allocation identifier valid until deletion.
using TextureId = uint32_t;
/// Low and high handle words matching a GLSL uvec2.
using TextureHandle = std::array<uint32_t, 2>;
/// Reserved for a missing allocation.
inline constexpr TextureId InvalidTextureId = 0;
} // namespace RenderPluginGL
