#pragma once

#include <RenderPlugin_GL/Render3D/Scene3D.hpp>

namespace RenderPluginGL
{
/// @brief Adapts the framework scene interface to the persistent renderer scene.
struct Scene3D::Submission final : GameFramework::Render::IRenderableScene3D
{
  /// @brief Borrows the scene for the current frame.
  explicit Submission(Scene3D & scene) noexcept;
  /// @brief Records a cube in scene submission order.
  virtual void AddCube(const GameFramework::Render::Cube & cube) override;
  /// @brief Sets the camera used to draw the scene's cubes.
  virtual void SetCamera(const GameFramework::Render::Camera & camera) override;

private:
  Scene3D & m_scene;
};
} // namespace RenderPluginGL
