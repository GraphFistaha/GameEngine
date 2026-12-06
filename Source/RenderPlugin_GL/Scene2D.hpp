#pragma once

#include <optional>
#include <vector>

#include <Render/Scene2d.hpp>

#include "Pipeline.hpp"

namespace RenderPluginGL
{
/// @brief Records 2D submissions and draws the background before the rectangles.
class Scene2D
{
public:
  explicit Scene2D(const GladGLContext & gl);
  GameFramework::Render::Scene2DUPtr Acquire();
  void BeginFrame() noexcept;
  void Draw();
  void Invalidate() noexcept;
  void Abandon() noexcept;

private:
  struct Submission;

  BackgroundPipeline m_backgroundPipeline;
  Rect2DPipeline m_rectanglePipeline;
  std::optional<GameFramework::Render::Color3f> m_background;
  std::vector<GameFramework::Render::Rect2d> m_rectangles;
};
} // namespace RenderPluginGL
