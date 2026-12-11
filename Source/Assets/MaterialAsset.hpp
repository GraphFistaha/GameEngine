#pragma once

#include <compare>
#include <filesystem>
#include <memory>
#include <optional>

#include <Assets/Asset.hpp>
#include <assets_export.h>

namespace Assets
{
/// @brief Stores a fragment shader reference and optional texture settings from a JSON material.
class ASSETS_EXPORT MaterialAsset final : public GameFramework::IAssetData
{
public:
  enum class Wrap
  {
    ClampToEdge,
    Repeat,
    MirroredRepeat
  };
  enum class Filter
  {
    Nearest,
    Linear
  };

  /// @brief Describes sampling for a texture with a single mip level.
  struct Sampler
  {
    Wrap wrapS = Wrap::ClampToEdge;
    Wrap wrapT = Wrap::ClampToEdge;
    Filter minFilter = Filter::Linear;
    Filter magFilter = Filter::Linear;

    /// @brief Orders sampler settings for reuse by renderer caches.
    auto operator<=>(const Sampler &) const = default;
  };

  /// @brief References decoded image data by virtual path and supplies its sampler settings.
  struct Texture
  {
    std::filesystem::path path;
    Sampler sampler;
  };

  /// @brief Reads JSON on the file-system thread and reports invalid materials by virtual path.
  static std::shared_ptr<MaterialAsset> Read(const std::filesystem::path & path);
  /// @brief Reports whether this material has a shader reference.
  bool IsReadyToUse() const noexcept override;
  /// @brief Returns the virtual fragment shader reference.
  const std::filesystem::path & GetFragmentShader() const noexcept;
  /// @brief Returns optional image and sampler configuration.
  const std::optional<Texture> & GetTexture() const noexcept;

private:
  /// @brief Takes ownership of validated material settings.
  MaterialAsset(std::filesystem::path shader, std::optional<Texture> texture);

  std::filesystem::path m_shader;
  std::optional<Texture> m_texture;
};
} // namespace Assets
