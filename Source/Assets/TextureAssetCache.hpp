#pragma once

#include <future>
#include <mutex>
#include <memory>
#include <unordered_map>

#include <Assets/AssetCache.hpp>
#include <Assets/TextureAsset.hpp>

namespace Assets
{
/// @brief Shares decoded images across outputs and joins outstanding loads on destruction.
class ASSETS_EXPORT TextureAssetCache final : public GameFramework::IAssetCache
{
public:
  using CachedAsset = TextureAsset;

private:
  friend class ScopedCacheRegistration;

  std::shared_ptr<void> m_registrationLifetime;

  /// @brief Reads bytes on the asset thread and schedules or waits for a UUID-keyed decode.
  virtual std::shared_ptr<GameFramework::IAssetData> LoadBase(const GameFramework::Asset * asset,
                                                              bool async) override;
  /// @brief Returns a published image without waiting for a decode in progress.
  virtual std::shared_ptr<GameFramework::IAssetData> GetBase(
    const GameFramework::Asset * asset) const noexcept override;

  using LoadResult = std::shared_future<std::shared_ptr<TextureAsset>>;

  /// @brief Reads a completed result, treating a failed decode as a missing image.
  static std::shared_ptr<TextureAsset> Result(const LoadResult & load, bool wait) noexcept;

  mutable std::mutex m_mutex;
  std::unordered_map<GameFramework::Uuid, LoadResult> m_images;
};
} // namespace Assets
