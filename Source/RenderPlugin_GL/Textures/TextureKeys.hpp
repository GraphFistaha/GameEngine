#pragma once

#include <unordered_map>

#include <Assets/AssetsRegistry.hpp>
#include <Render/Internal/TexturePalette.hpp>

namespace RenderPluginGL
{
/// @brief Resolves virtual paths and UUIDs and publishes successful palette uploads.
class TextureKeys final
{
public:
  using Id = GameFramework::Render::TexturePalette::TextureId;

  /// @brief Returns a published ID, including an entry uploaded before path registration.
  std::optional<Id> Get(const GameFramework::Uuid & asset) const
  {
    if (const auto id = Find(m_assets, asset))
      return id;
    if (const auto * info = GameFramework::GetAssetsRegistry().GetAsset(asset))
      return Find(m_paths, info->GetPath().lexically_normal());
    return std::nullopt;
  }

  /// @brief Caches a successful upload by UUID.
  template<class Upload>
  std::optional<Id> Store(const GameFramework::Uuid & asset, Upload upload)
  {
    if (asset.IsNull())
      return std::nullopt;
    if (const auto id = Get(asset))
      return id;
    return StoreKey(m_assets, asset, upload);
  }

  /// @brief Resolves registered paths to UUIDs and caches other paths directly.
  template<class Upload>
  std::optional<Id> Store(const std::filesystem::path & path, Upload upload)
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

private:
  /// @brief Returns the ID stored under an exact cache key.
  template<class Map, class Key>
  static std::optional<Id> Find(const Map & ids, const Key & key)
  {
    const auto entry = ids.find(key);
    return entry == ids.end() ? std::nullopt : entry->second;
  }

  /// @brief Allocates the cache entry before uploading and rolls it back on failure.
  template<class Map, class Key, class Upload>
  static std::optional<Id> StoreKey(Map & ids, const Key & key, Upload upload)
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

  std::unordered_map<GameFramework::Uuid, std::optional<Id>> m_assets;
  std::unordered_map<std::filesystem::path, std::optional<Id>> m_paths;
};
} // namespace RenderPluginGL
