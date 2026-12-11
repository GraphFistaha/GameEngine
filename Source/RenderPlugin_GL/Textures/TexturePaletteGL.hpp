#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <span>

#include <Assets/MaterialAsset.hpp>
#include <glad/gl.h>
#include <Utility/Uuid.hpp>

namespace RenderPluginGL
{
class Program;

/// @brief Stores shader-addressable textures and samplers on one GL context.
class TexturePaletteGL
{
public:
  using Sampler = Assets::MaterialAsset::Sampler;
  using TextureId = std::uint64_t;

  /// @brief Supplies tightly packed RGBA8 pixels for a synchronous upload.
  struct TextureData
  {
    unsigned width;
    unsigned height;
    std::span<const unsigned char> rgba;

    /// @brief Checks whether the view contains one RGBA8 pixel per texel.
    bool HasValidPixels() const noexcept;
  };

  /// @brief Identifies the sampler uniform, starting texture unit, and uploaded image.
  struct Binding
  {
    const char * sampler;
    unsigned firstSlot;
    TextureId texture;
  };

  /// @brief Deletes samplers after the derived palette releases its texture bindings.
  virtual ~TexturePaletteGL();

  /// @brief Binds an uploaded texture with the material's sampler settings.
  virtual bool BindSampled(const Program & program, const Binding & binding,
                           const GameFramework::Uuid & asset, const Sampler & settings) = 0;

  /// @brief Uploads a new asset or returns its existing palette-local ID.
  virtual std::optional<TextureId> UploadTexture(const GameFramework::Uuid & asset,
                                                 TextureData data) = 0;
  /// @brief Finds an uploaded asset. Zero is a valid ID.
  virtual std::optional<TextureId> GetTextureId(const GameFramework::Uuid & asset) const = 0;

protected:
  /// @brief Associates the sampler cache with the palette's context lifetime.
  TexturePaletteGL(const GladGLContext & gl, const bool & contextAlive) noexcept;
  /// @brief Returns a sampler configured on the current context, or zero on failure.
  GLuint GetSampler(const Sampler & settings);

private:
  const GladGLContext & m_samplerGL;
  const bool & m_samplerContextAlive;
  std::map<Sampler, GLuint> m_samplers;
};
} // namespace RenderPluginGL
