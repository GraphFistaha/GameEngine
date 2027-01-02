//=========================================
/// \file    SamplerDesc.hpp
/// \brief   Portable texture sampling settings.
//=========================================
#pragma once

#include <compare>
#include <cstdint>

namespace GameFramework
{
/// Chooses how a sample combines neighboring texels.
enum class TextureFilter : uint8_t
{
  Nearest,
  Linear
};

/// Chooses how coordinates outside the image map to its texels.
enum class TextureWrap : uint8_t
{
  Repeat,
  MirroredRepeat,
  ClampToEdge
};

/// Describes normalized sampling settings shared by material slots and renderers.
struct SamplerDesc
{
  TextureFilter minFilter = TextureFilter::Linear;
  TextureFilter magFilter = TextureFilter::Linear;
  TextureWrap wrapU = TextureWrap::Repeat;
  TextureWrap wrapV = TextureWrap::Repeat;

  /// Compares the complete sampler configuration for resource reuse.
  auto operator<=>(const SamplerDesc &) const = default;
};
} // namespace GameFramework
