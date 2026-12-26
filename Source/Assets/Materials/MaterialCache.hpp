//=========================================
/// \file    MaterialCache.hpp
/// \brief   Shared cache of validated material definitions.
//=========================================
#pragma once

#include <unordered_map>

#include <Assets/AssetCache.hpp>
#include <Materials/Material.hpp>

namespace Assets
{
/// @brief Retains parsed materials and remembers failed reads by UUID until shutdown.
class ASSETS_API MaterialCache final : public GameFramework::IAssetCache
{
public:
  using CachedAsset = Material;

  /// @brief Creates an empty cache.
  MaterialCache();
  /// @brief Releases the cache's shared references.
  virtual ~MaterialCache() override;

private:
  /// @brief Reads and validates the logical shader reference or returns an empty path.
  static std::filesystem::path ReadFragmentShader(const std::filesystem::path & materialPath);

  /// @brief Loads synchronously for either async value. Returns null on failure.
  virtual std::shared_ptr<GameFramework::IAssetData> LoadBase(const GameFramework::Asset * asset,
                                                              bool async = true) override;
  /// @brief Looks up a cached material without reading files or inserting entries.
  virtual std::shared_ptr<GameFramework::IAssetData> GetBase(
    const GameFramework::Asset * asset) const noexcept override;

  std::unordered_map<GameFramework::Uuid, std::shared_ptr<Material>> m_materials;
};
} // namespace Assets
