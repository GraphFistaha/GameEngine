#pragma once


#include <unordered_map>

#include "TexturePaletteGL.hpp"

namespace RenderPluginGL
{
/// @brief Owns resident 2D texture handles on one GL context.
class BindlessTexturePalette final : public TexturePaletteGL
{
public:
  /// @brief Captures the current context's texture limits.
  BindlessTexturePalette(const GladGLContext & gl, const bool & contextAlive);
  /// @brief Releases resident handles after outstanding draws finish.
  virtual ~BindlessTexturePalette() override;
  /// @brief Prevents duplication of resident handles and textures.
  BindlessTexturePalette(const BindlessTexturePalette &) = delete;
  /// @brief Prevents duplication of resident handles and textures.
  BindlessTexturePalette & operator=(const BindlessTexturePalette &) = delete;

  /// @brief Checks whether the GL extension and required entry points are available.
  static bool IsSupported(const GladGLContext & gl) noexcept;
  /// @brief Sets an existing resident handle in a compatible GL sampler uniform.
  virtual bool BindToPipeline(GameFramework::Render::RenderPipeline & pipeline,
                              const Binding & binding) const override;
  /// @brief Binds the uploaded image with the material sampler on the current context.
  bool BindSampled(GameFramework::Render::RenderPipeline & pipeline, Binding binding,
                   const GameFramework::Uuid & asset, const Sampler & settings) override;
  /// @brief Uploads RGBA8 pixels under the given UUID.
  virtual std::optional<TextureId> UploadTexture(const GameFramework::Uuid & asset,
                                                 TextureData data) override;
  /// @brief Looks up a previously uploaded texture's resident handle.
  virtual std::optional<TextureId> GetTextureId(const GameFramework::Uuid & asset) const override;

private:
  /// @brief Stores a texture name and its resident shader handle.
  struct TextureObject
  {
    GLuint name = 0;
    TextureId handle = 0;
    std::unordered_map<GLuint, TextureId> sampledHandles;
  };

  /// @brief Creates, uploads, and makes a texture resident on the current context.
  bool Upload(TextureData data, TextureObject & texture) noexcept;

  const GladGLContext & m_gl;
  const bool & m_contextAlive;
  unsigned m_maxSize;
  std::unordered_map<GameFramework::Uuid, TextureObject> m_textures;
};
} // namespace RenderPluginGL
