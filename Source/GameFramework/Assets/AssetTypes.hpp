//=========================================
/// \file    AssetTypes.hpp
/// \brief   Declares shared asset categories.
//=========================================
#pragma once

namespace GameFramework
{
/// Identifies the kind of resource described by an asset.
enum class AssetType
{
  Unknown,
  Text,          ///< .txt, .md
  Config,        ///< .json, .ini
  Picture,       ///< .bmp, .png, jpg, dds, tga
  Audio,         ///< wav, mp3, ogg
  ShaderSource,  ///< glsl, hlsl, vert, frag, geom
  ShaderBinary,  ///< spv, dxil, cso
  ShaderInclude, ///< inc, hlsli, glsli
  Material,      ///< mat
};

namespace AssetTypes
{
using enum AssetType;
}
} // namespace GameFramework
