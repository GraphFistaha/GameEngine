#pragma once

#include <Render/Color.hpp>

#include "../Program.hpp"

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

  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Links the pipeline program and looks up its uniforms.
  void InitShaders();

  const GladGLContext & m_gl;
  Program m_program;
  GLuint m_vao = 0;
  GLint m_color = -1;
};
} // namespace RenderPluginGL
