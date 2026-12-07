#pragma once

#include <GameFramework_def.h>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>

#include <Utility/Uuid.hpp>

namespace GameFramework::Render
{
class RenderPipeline;

/// @brief Stores shader-addressable textures in one renderer resource domain.
class TexturePalette
{
public:
  using TextureId = std::uint64_t;

  /// @brief Supplies tightly packed RGBA8 pixels for a synchronous upload.
  struct TextureData
  {
    unsigned width;
    unsigned height;
    std::span<const unsigned char> rgba;
  };

  /// @brief Identifies the pipeline resource and an optional texture to select.
  struct Binding
  {
    const char * sampler;
    unsigned firstSlot = 0;
    std::optional<TextureId> texture;
  };

  /// @brief Releases palette resources according to the renderer's context lifetime.
  virtual GAME_FRAMEWORK_API ~TexturePalette();
  /// @brief Binds the palette to a compatible pipeline and reports binding failure.
  virtual bool BindToPipeline(RenderPipeline & pipeline, const Binding & binding) const = 0;
  /// @brief Uploads a new asset or returns its existing palette-local ID.
  virtual std::optional<TextureId> UploadTexture(const Uuid & asset, TextureData data) = 0;
  /// @brief Uploads by virtual path, sharing the UUID key when registered.
  virtual std::optional<TextureId> UploadTexture(const std::filesystem::path & path,
                                                 TextureData data) = 0;
  /// @brief Returns the ID of an uploaded asset. Zero is a valid ID.
  virtual std::optional<TextureId> GetTextureId(const Uuid & asset) const = 0;
};
} // namespace GameFramework::Render
