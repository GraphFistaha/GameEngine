#pragma once

#include <compare>
#include <filesystem>
#include <memory>
#include <optional>

#include <Assets/Asset.hpp>
#include <Assets/Assets_def.h>

namespace Assets
{
/// @brief Controls how texture coordinates outside the image are sampled.
enum class TextureWrap
{
  ClampToEdge,   ///< Use the closest edge texel.
  Repeat,        ///< Tile the image.
  MirroredRepeat ///< Alternate the orientation of successive tiles.
};

/// @brief Controls how texels within one mip level are sampled.
enum class TextureFilter
{
  Nearest, ///< Sample the nearest texel.
  Linear   ///< Blend neighboring texels.
};

/// @brief Describes sampling for a texture with a single mip level.
struct TextureSampler
{
  TextureWrap wrapS = TextureWrap::ClampToEdge;
  TextureWrap wrapT = TextureWrap::ClampToEdge;
  TextureFilter minFilter = TextureFilter::Linear;
  TextureFilter magFilter = TextureFilter::Linear;

  /// @brief Orders sampler settings for reuse by renderer caches.
  auto operator<=>(const TextureSampler &) const = default;
};

/// @brief References decoded image data by virtual path and supplies its sampler settings.
struct MaterialTexture
{
  std::filesystem::path path;
  TextureSampler sampler;
};

/// @brief Stores a fragment shader reference and optional texture settings from a JSON material.
class ASSETS_API MaterialAsset final : public GameFramework::IAssetData
{
public:
  /// @brief Reads JSON on the file-system thread and reports invalid materials by virtual path.
  static std::shared_ptr<MaterialAsset> Read(const std::filesystem::path & path);
  /// @brief Reports whether this material has a shader reference.
  bool IsReadyToUse() const noexcept override;
  /// @brief Returns the virtual fragment shader reference.
  std::filesystem::path GetFragmentShader() const;
  /// @brief Returns optional image and sampler configuration.
  std::optional<MaterialTexture> GetTexture() const;

private:
  /// @brief Takes ownership of validated material settings.
  MaterialAsset(std::filesystem::path shader, std::optional<MaterialTexture> texture);

  std::filesystem::path m_shader;
  std::optional<MaterialTexture> m_texture;
};
} // namespace Assets
