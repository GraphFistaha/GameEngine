#include "TextureAssetCache.hpp"

#include <chrono>

namespace Assets
{
std::shared_ptr<TextureAsset> TextureAssetCache::Result(const LoadResult & load, bool wait) noexcept
{
  if (!wait && load.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
    return {};
  try
  {
    return load.get();
  }
  catch (...)
  {
    return {};
  }
}

std::shared_ptr<GameFramework::IAssetData> TextureAssetCache::LoadBase(
  const GameFramework::Asset * asset, bool async)
{
  if (!asset)
    return {};

  LoadResult load;
  {
    const std::scoped_lock lock(m_mutex);
    const auto id = asset->GetUUID();
    auto entry = m_images.find(id);
    if (entry == m_images.end())
    {
      const auto policy = async ? std::launch::async : std::launch::deferred;
      auto decode = [encoded = TextureAsset::ReadEncoded(asset->GetPath())]() mutable
      {
        const auto bytes = std::move(encoded);
        return TextureAsset::Decode(bytes);
      };
      entry = m_images.emplace(id, std::async(policy, std::move(decode)).share()).first;
    }
    load = entry->second;
  }
  return Result(load, !async);
}

std::shared_ptr<GameFramework::IAssetData> TextureAssetCache::GetBase(
  const GameFramework::Asset * asset) const noexcept
{
  if (!asset)
    return {};
  const std::scoped_lock lock(m_mutex);
  const auto entry = m_images.find(asset->GetUUID());
  return entry == m_images.end() ? nullptr : Result(entry->second, false);
}
} // namespace Assets
