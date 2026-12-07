#include "TextureKeys.hpp"

#include <Assets/AssetsRegistry.hpp>

namespace
{
using Id = RenderPluginGL::TextureKeys::Id;

/// @brief Returns the ID stored under an exact cache key.
template<class Map, class Key>
std::optional<Id> Find(const Map & ids, const Key & key)
{
  const auto entry = ids.find(key);
  return entry == ids.end() ? std::nullopt : entry->second;
}

/// @brief Allocates the cache entry before uploading and rolls it back on failure.
template<class Map, class Key>
std::optional<Id> StoreKey(Map & ids, const Key & key,
                           const RenderPluginGL::TextureKeys::Upload & upload)
{
  const auto entry = ids.try_emplace(key).first;
  try
  {
    entry->second = upload();
  }
  catch (...)
  {
    ids.erase(entry);
    throw;
  }
  if (entry->second)
    return entry->second;
  ids.erase(entry);
  return std::nullopt;
}
} // namespace

namespace RenderPluginGL
{
std::optional<TextureKeys::Id> TextureKeys::Get(const GameFramework::Uuid & asset) const
{
  if (const auto id = Find(m_assets, asset))
    return id;
  if (const auto * info = GameFramework::GetAssetsRegistry().GetAsset(asset))
    return Find(m_paths, info->GetPath().lexically_normal());
  return std::nullopt;
}

std::optional<TextureKeys::Id> TextureKeys::Store(const GameFramework::Uuid & asset,
                                                  const Upload & upload)
{
  if (asset.IsNull())
    return std::nullopt;
  if (const auto id = Get(asset))
    return id;
  return StoreKey(m_assets, asset, upload);
}

std::optional<TextureKeys::Id> TextureKeys::Store(const std::filesystem::path & path,
                                                  const Upload & upload)
{
  if (path.empty())
    return std::nullopt;
  const auto normalized = path.lexically_normal();
  const auto & registry = GameFramework::GetAssetsRegistry();
  const auto * info = registry.GetAsset(path);
  if (!info && path != normalized)
    info = registry.GetAsset(normalized);
  if (info)
    return Store(info->GetUUID(), upload);
  if (const auto id = Find(m_paths, normalized))
    return id;
  return StoreKey(m_paths, normalized, upload);
}
} // namespace RenderPluginGL
