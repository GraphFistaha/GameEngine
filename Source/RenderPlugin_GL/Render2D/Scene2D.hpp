#pragma once

#include <optional>
#include <vector>

#include <Render/Scene2d.hpp>

#include <RenderPlugin_GL/Render2D/BackgroundPipeline.hpp>
#include <RenderPlugin_GL/Render2D/Rect2DPipeline.hpp>

namespace RenderPluginGL
{
/// @brief Records 2D submissions and draws the background before the rectangles.
class Scene2D
{
public:
  /// @brief Creates the scene and its default pipelines on the current context.
  explicit Scene2D(const GladGLContext & gl);
  /// @brief Returns a game-facing submission handle for the current frame.
  GameFramework::Render::Scene2DUPtr Acquire();
  /// @brief Clears the previous frame's recorded scene data.
  void BeginFrame() noexcept;
  /// @brief Executes the scene's pipelines in draw order with its context current.
  void Draw();
  /// @brief Reloads the scene's pipeline shaders while its GL context is current.
  void Invalidate();
  /// @brief Discards pipeline handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  struct Submission;

  BackgroundPipeline m_backgroundPipeline;
  Rect2DPipeline m_rectanglePipeline;
  std::optional<GameFramework::Render::Color3f> m_background;
  std::vector<GameFramework::Render::Rect2d> m_rectangles;
};
} // namespace RenderPluginGL
