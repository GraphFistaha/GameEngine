#pragma once

#include <Render/Color.hpp>

#include "../Program.hpp"
#include "../ShaderReload.hpp"

namespace RenderPluginGL
{
/// @brief Draws the scene background as a full-screen triangle.
class BackgroundPipeline final
{
public:
  /// @brief Allocates the pipeline's VAO on the current GL context.
  explicit BackgroundPipeline(const GladGLContext & gl);
  /// @brief Deletes the VAO and program while the owning GL context is current.
  ~BackgroundPipeline();
  /// @brief Draws the background with the submitted color.
  void Draw(const GameFramework::Render::Color3f & color);

  /// @brief Schedules a shader source check before a later draw.
  void Invalidate() noexcept { m_shaders.Invalidate(); }
  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Refreshes uniform locations after successful program relinking.
  void UpdateUniforms() noexcept;

  const GladGLContext & m_gl;
  Program m_program;
  ShaderReload m_shaders;
  GLuint m_vao = 0;
  GLint m_color = -1;
};
} // namespace RenderPluginGL
