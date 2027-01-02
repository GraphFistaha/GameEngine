//=========================================
/// \file MaterialData.hpp
/// \brief Object storage shared with Cube.vert and Material.glsl.
//=========================================
#pragma once

#include <compare>
#include <cstddef>
#include <type_traits>

#include <Game/Math.hpp>
#include <Textures/TextureId.hpp>

namespace RenderPluginGL
{
/// Resident sampler handles. Zero means the slot is absent.
struct alignas(8) MaterialData
{
  TextureHandle diffuseTexture{};
  TextureHandle normalTexture{};

  auto operator<=>(const MaterialData &) const = default;
};

/// One std430 object at the indirect command's base instance plus instance index.
struct alignas(16) InstanceData
{
  GameFramework::Mat4f transform;
  MaterialData material;
};

static_assert(sizeof(MaterialData) == 16 && offsetof(MaterialData, normalTexture) == 8);
static_assert(std::is_standard_layout_v<InstanceData> &&
              std::is_trivially_copyable_v<InstanceData>);
static_assert(sizeof(InstanceData) == 80 && offsetof(InstanceData, material) == 64);
} // namespace RenderPluginGL
