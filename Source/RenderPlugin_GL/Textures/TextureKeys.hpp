#pragma once

#include <functional>
#include <unordered_map>

#include <Render/Internal/TexturePalette.hpp>

namespace RenderPluginGL
{
/// @brief Resolves virtual paths and UUIDs and publishes successful palette uploads.
class TextureKeys final
{
public:
  using Id = GameFramework::Render::TexturePalette::TextureId;
  using Upload = std::function<std::optional<Id>()>;

  /// @brief Returns a published ID, including an entry uploaded before path registration.
  std::optional<Id> Get(const GameFramework::Uuid & asset) const;

  /// @brief Caches a successful upload by UUID.
  std::optional<Id> Store(const GameFramework::Uuid & asset, const Upload & upload);

  /// @brief Resolves registered paths to UUIDs and caches other paths directly.
  std::optional<Id> Store(const std::filesystem::path & path, const Upload & upload);

private:
  std::unordered_map<GameFramework::Uuid, std::optional<Id>> m_assets;
  std::unordered_map<std::filesystem::path, std::optional<Id>> m_paths;
};
} // namespace RenderPluginGL
