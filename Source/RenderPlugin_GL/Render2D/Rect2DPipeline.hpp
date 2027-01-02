#pragma once

#include <span>

#include <Render/Primitive2d/Rect2d.hpp>

#include <Shaders/Program.h>

namespace RenderPluginGL
{
/// @brief Draws the 2D rectangles in submission order.
class Rect2DPipeline final
{
public:
  /// @brief Allocates the pipeline's VAO on the current GL context.
  Rect2DPipeline();
  /// @brief Deletes the VAO and program while the owning GL context is current.
  ~Rect2DPipeline();
  /// @brief Draws the submitted rectangles with the 2D shader.
  void Draw(std::span<const GameFramework::Render::Rect2d> rectangles);

  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Links the pipeline program and looks up its uniforms.
  void InitShaders();

  Program m_program;
  GLuint m_vao = 0;
  GLint m_rect = -1;
};
} // namespace RenderPluginGL
