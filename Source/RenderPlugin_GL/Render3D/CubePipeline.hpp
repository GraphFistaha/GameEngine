#pragma once

#include <Render/Internal/RenderPipeline.hpp>
#include <RenderPlugin_GL/Textures/TexturePaletteGL.hpp>
#include <Render/Primitive3d/Cube.hpp>
#include <RenderPlugin_GL/Program.hpp>

namespace RenderPluginGL
{
/// @brief Draws depth-tested cubes with one material program.
class CubePipeline final : public GameFramework::Render::RenderPipeline
{
public:
  /// @brief Allocates the pipeline's VAO on the current GL context.
  explicit CubePipeline(const GladGLContext & gl, std::filesystem::path material = {},
                        TexturePaletteGL * palette = nullptr,
                        bool bindless = false);
  /// @brief Deletes the VAO and program while the owning GL context is current.
  virtual ~CubePipeline() override;
  /// @brief Draws a cube or returns false when no program is available.
  bool Draw(const GameFramework::Render::Cube & cube, const GameFramework::Mat4f & view,
            const GameFramework::Mat4f & projection);

  /// @brief Reloads changed shaders while the owning GL context is current.
  void Invalidate();
  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

  /// @brief Returns the linked program if it belongs to the supplied context.
  const Program * GetLinkedProgram(const GladGLContext & gl) const noexcept;

private:
  /// @brief Links pipeline shaders, optionally refreshing the material cache from disk.
  void InitShaders(bool reloadMaterial);

  /// @brief Loads and binds the material texture on the current context when ready.
  bool BindTexture();

  const GladGLContext & m_gl;
  Program m_program;
  const std::filesystem::path m_materialPath;
  TexturePaletteGL * const m_palette;
  const bool m_bindless;
  std::optional<Assets::MaterialAsset::Texture> m_texture;
  GameFramework::Uuid m_textureAsset;
  std::optional<GameFramework::Render::TexturePalette::TextureId> m_textureId;
  GLint m_textureUniform = -1;
  GLuint m_vao = 0;
  GLint m_model = -1;
  GLint m_view = -1;
  GLint m_projection = -1;
};
} // namespace RenderPluginGL
