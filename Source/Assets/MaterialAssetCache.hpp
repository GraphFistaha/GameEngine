#pragma once

#include <memory>
#include <unordered_map>

#include <Assets/AssetCache.hpp>
#include <Assets/MaterialAsset.hpp>

namespace Assets
{
/// @brief Caches parsed materials by UUID for callers on the virtual file-system thread.
class ASSETS_EXPORT MaterialAssetCache final : public GameFramework::IAssetCache
{
public:
  using CachedAsset = MaterialAsset;

  /// @brief Replaces the cached result with a fresh read, returning an empty pointer on failure.
  std::shared_ptr<MaterialAsset> Reload(const GameFramework::Asset * asset);

private:
  friend class ScopedCacheRegistration;

  std::shared_ptr<void> m_registrationLifetime;

  /// @brief Loads an uncached material synchronously or returns its cached result.
  std::shared_ptr<GameFramework::IAssetData> LoadBase(const GameFramework::Asset * asset,
                                                      bool async) override;
  /// @brief Returns the cached material if a successful read has been published.
  std::shared_ptr<GameFramework::IAssetData> GetBase(
    const GameFramework::Asset * asset) const noexcept override;

  std::unordered_map<GameFramework::Uuid, std::shared_ptr<MaterialAsset>> m_materials;
};
} // namespace Assets
