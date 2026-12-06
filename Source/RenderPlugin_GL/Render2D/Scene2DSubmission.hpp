#pragma once

#include "Scene2D.hpp"

namespace RenderPluginGL
{
/// @brief Adapts the framework scene interface to the persistent renderer scene.
struct Scene2D::Submission final : GameFramework::Render::IRenderableScene2D
{
  /// @brief Borrows the scene for the current frame.
  explicit Submission(Scene2D & scene) noexcept;
  /// @brief Publishes the submitted background when the game releases the handle.
  ~Submission() override;
  /// @brief Stores the background color until the handle is released.
  void SetBackground(const GameFramework::Render::Color3f & color) override;
  /// @brief Records a rectangle in scene submission order.
  void AddRect(const GameFramework::Render::Rect2d & rectangle) override;

private:
  Scene2D & m_scene;
  std::optional<GameFramework::Render::Color3f> m_background;
};
} // namespace RenderPluginGL
