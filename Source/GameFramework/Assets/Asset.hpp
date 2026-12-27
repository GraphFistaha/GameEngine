//=========================================
/// \file    Asset.hpp
/// \brief   Declares catalog metadata and loaded asset data.
//=========================================
#pragma once

#include <GameFramework_def.h>

#include <cstddef>
#include <filesystem>
#include <memory>

#include <Utility/Uuid.hpp>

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

/// Stores metadata independently of the loaded resource.
struct GAME_FRAMEWORK_API Asset final
{
  /// Creates an invalid asset with a null UUID and an empty path.
  Asset();
  /// Creates metadata for a catalog entry.
  explicit Asset(AssetType type, const Uuid & uuid, const std::filesystem::path & path);
  /// Releases the stored path.
  ~Asset() noexcept;
  /// Transfers metadata from another asset.
  Asset(Asset && rhs) noexcept;
  /// Replaces metadata by moving from another asset.
  Asset & operator=(Asset && rhs) noexcept;
  /// Copies the metadata and its path.
  Asset(const Asset & rhs);
  /// Replaces metadata with an independent copy.
  Asset & operator=(const Asset & rhs);

public:
  /// Returns whether the asset has a known type.
  explicit operator bool() const noexcept;
  /// Returns the catalog identifier.
  Uuid GetUUID() const noexcept;
  /// Returns the virtual path.
  std::filesystem::path GetPath() const noexcept;
  /// Returns the asset category.
  AssetType GetType() const noexcept;

private:
  /// Holds the metadata inside the inline storage.
  struct Impl;
  alignas(std::filesystem::path) std::byte m_impl[64];
};
using AssetUPtr = std::unique_ptr<Asset>;


/// Provides the common interface for loaded resources.
struct IAssetData
{
  /// Releases the resource.
  virtual ~IAssetData() = default;
  /// Supports the legacy readiness query.
  [[deprecated("Asset data must be valid upon construction.")]]
  virtual GAME_FRAMEWORK_API bool IsReadyToUse() const noexcept;
};
} // namespace GameFramework
