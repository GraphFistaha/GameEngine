//=========================================
/// \file    TextureSlot.hpp
/// \brief   Image references and fixed material semantics.
//=========================================
#pragma once

#include <cstdint>

#include <Assets/Asset.hpp>
#include <Render/Textures/SamplerDesc.hpp>

namespace GameFramework
{
/// Identifies the shader field independently of the order in the material.
enum class TextureSemantic : uint8_t
{
  Diffuse,
  Normal
};

/// Owns the picture metadata and sampler settings for one material field.
struct TextureSlot
{
  TextureSemantic semantic = TextureSemantic::Diffuse;
  Asset picture;
  SamplerDesc sampler;
};
} // namespace GameFramework
