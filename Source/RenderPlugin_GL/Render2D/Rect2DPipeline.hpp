#pragma once

#include <span>

#include <Render/Primitive2d/Rect2d.hpp>

#include "../Program.hpp"
#include "../ShaderReload.hpp"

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
  GLint m_rect = -1;
};
} // namespace RenderPluginGL
