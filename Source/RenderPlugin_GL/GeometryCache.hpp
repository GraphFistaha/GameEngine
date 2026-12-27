//=========================================
/// \file GeometryCache.hpp
/// \brief Contract for material-grouped indexed geometry.
//=========================================
#pragma once

#include <concepts>
#include <filesystem>

#include <DrawCall.hpp>
#include <MaterialGroup.hpp>

namespace RenderPluginGL
{
/// Collects one frame of instances while retaining the geometry across frames.
template<typename T, typename Object>
concept GeometryCache = requires(T & cache, const T & constCache, const Object & object, MaterialGroup group) {
  { T::GetVertexShaderPath() } -> std::same_as<std::filesystem::path>;
  { cache.Clear() } -> std::same_as<void>;
  { cache.Push(group, object) } -> std::same_as<void>;
  { constCache.GetDrawCommand(group) } -> std::same_as<DrawCall>;
  { constCache.Bind() } -> std::same_as<void>;
};
} // namespace RenderPluginGL
