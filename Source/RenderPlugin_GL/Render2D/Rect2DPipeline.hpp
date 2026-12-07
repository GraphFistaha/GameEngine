#pragma once

#include <span>

#include <Render/Primitive2d/Rect2d.hpp>

#include <RenderPlugin_GL/Program.hpp>

namespace RenderPluginGL
{
/// @brief Draws the 2D rectangles in submission order.
class Rect2DPipeline final
{
public:
  /// @brief Allocates the pipeline's VAO on the current GL context.
  explicit Rect2DPipeline(const GladGLContext & gl);
  /// @brief Deletes the VAO and program while the owning GL context is current.
  ~Rect2DPipeline();
  /// @brief Draws the submitted rectangles with the 2D shader.
  void Draw(std::span<const GameFramework::Render::Rect2d> rectangles);

  /// @brief Reloads changed shaders while the owning GL context is current.
  void Invalidate();
  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Loads and links the pipeline shaders and refreshes the uniform locations.
  void InitShaders();

  const GladGLContext & m_gl;
  Program m_program;
  GLuint m_vao = 0;
  GLint m_rect = -1;
};
} // namespace RenderPluginGL
