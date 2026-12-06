#pragma once

#include <Render/Color.hpp>

#include "../PipelineResources.hpp"

namespace RenderPluginGL
{
/// @brief Draws the scene background as a full-screen triangle.
class BackgroundPipeline final
{
public:
  /// @brief Allocates the pipeline's VAO on the current GL context.
  explicit BackgroundPipeline(const GladGLContext & gl);
  /// @brief Draws the background with the submitted color.
  void Draw(const GameFramework::Render::Color3f & color);

  /// @brief Schedules a shader source check before a later draw.
  void Invalidate() noexcept { m_resources.Invalidate(); }
  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept { m_resources.Abandon(); }

private:
  /// @brief Refreshes uniform locations after successful program relinking.
  void UpdateUniforms(const Program & program) noexcept;

  PipelineResources m_resources;
  GLint m_color = -1;
};
} // namespace RenderPluginGL
