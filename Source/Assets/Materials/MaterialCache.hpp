//=========================================
/// \file    MaterialCache.hpp
/// \brief   Shared cache of validated material definitions.
//=========================================
#pragma once

#include <memory>
#include <optional>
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
  // No result means queued. A completed null result remembers a failed read.
  using LoadResult = std::optional<std::shared_ptr<Material>>;

  /// @brief On the launcher thread, queue a read or complete it now. Pending loads return null.
  virtual std::shared_ptr<GameFramework::IAssetData> LoadBase(const GameFramework::Asset * asset,
                                                              bool async = true) override;
  /// @brief Looks up a cached material without reading files or inserting entries.
  virtual std::shared_ptr<GameFramework::IAssetData> GetBase(
    const GameFramework::Asset * asset) const noexcept override;

  std::unordered_map<GameFramework::Uuid, std::shared_ptr<LoadResult>> m_materials;
};
} // namespace Assets
