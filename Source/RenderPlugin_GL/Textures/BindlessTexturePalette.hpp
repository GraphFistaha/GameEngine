#pragma once

#include <map>

#include <RenderPlugin_GL/Textures/TextureKeys.hpp>
#include <RenderPlugin_GL/Textures/TexturePaletteGL.hpp>

namespace RenderPluginGL
{
/// @brief Owns resident 2D texture handles on one GL context.
class BindlessTexturePalette final : public GameFramework::Render::TexturePalette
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
  /// @brief Uploads RGBA8 pixels under the given UUID.
  virtual std::optional<TextureId> UploadTexture(const GameFramework::Uuid & asset,
                                                 TextureData data) override;
  /// @brief Uploads RGBA8 pixels under the given virtual path.
  virtual std::optional<TextureId> UploadTexture(const std::filesystem::path & path,
                                                 TextureData data) override;
  /// @brief Looks up a previously uploaded texture's resident handle.
  virtual std::optional<TextureId> GetTextureId(const GameFramework::Uuid & asset) const override;

private:
  /// @brief Creates a texture and makes its handle resident before publishing it.
  std::optional<TextureId> Upload(TextureData data);

  const GladGLContext & m_gl;
  const bool & m_contextAlive;
  unsigned m_maxSize;
  TextureKeys m_keys;
  std::map<TextureId, GLuint> m_textures;
};
} // namespace RenderPluginGL
