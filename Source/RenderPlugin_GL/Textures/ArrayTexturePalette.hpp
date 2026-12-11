#pragma once

#include <array>
#include <unordered_map>

#include "TexturePaletteGL.hpp"

namespace RenderPluginGL
{
/// @brief Stores square RGBA8 textures in eight growable OpenGL array buckets.
class ArrayTexturePalette final : public TexturePaletteGL
{
public:
  /// @brief Captures array limits from the current context without allocating texture storage.
  ArrayTexturePalette(const GladGLContext & gl, const bool & contextAlive);
  /// @brief Deletes bucket textures while the owning GL context is current.
  virtual ~ArrayTexturePalette() override;
  /// @brief Prevents duplicate ownership of array textures.
  ArrayTexturePalette(const ArrayTexturePalette &) = delete;
  /// @brief Prevents duplicate ownership of array textures.
  ArrayTexturePalette & operator=(const ArrayTexturePalette &) = delete;

  /// @brief Binds the eight bucket textures to consecutive sampler slots.
  virtual bool BindToPipeline(GameFramework::Render::RenderPipeline & pipeline,
                              const Binding & binding) const override;
  /// @brief Binds the uploaded image with the material sampler on the current context.
  bool BindSampled(GameFramework::Render::RenderPipeline & pipeline, Binding binding,
                   const GameFramework::Uuid & asset, const Sampler & settings) override;
  /// @brief Uploads a square image under the UUID and returns its packed ID.
  virtual std::optional<TextureId> UploadTexture(const GameFramework::Uuid & asset,
                                                 TextureData data) override;
  /// @brief Looks up a packed bucket and layer ID for the asset.
  virtual std::optional<TextureId> GetTextureId(const GameFramework::Uuid & asset) const override;

private:
  /// @brief Binds the bucket arrays and applies a sampler to all palette slots.
  bool Bind(GameFramework::Render::RenderPipeline & pipeline, const Binding & binding,
            GLuint sampler) const;

  static constexpr unsigned MinSide = 32;
  static constexpr unsigned BucketCount = 8;
  static constexpr unsigned BucketBits = 3;

  /// @brief Tracks a texture allocation and its published layer count.
  struct Bucket
  {
    GLuint texture = 0;
    GLsizei capacity = 0;
    GLsizei layers = 0;
  };

  /// @brief Uploads one layer, replacing its bucket only after successful growth.
  std::optional<TextureId> UploadLayer(TextureData data) noexcept;
  /// @brief Copies published layers at matching indices using GL 3.3 framebuffer blits.
  bool CopyLayers(const Bucket & source, GLuint destination, GLsizei side) const noexcept;
  /// @brief Allocates replacement storage and populates it before publishing the name.
  GLuint Grow(const Bucket & bucket, GLsizei capacity, TextureData data) const noexcept;

  const GladGLContext & m_gl;
  const bool & m_contextAlive;
  unsigned m_maxSize;
  unsigned m_textureUnits;
  GLsizei m_maxLayers;
  std::array<Bucket, BucketCount> m_buckets{};
  std::unordered_map<GameFramework::Uuid, TextureId> m_ids;
};
} // namespace RenderPluginGL
