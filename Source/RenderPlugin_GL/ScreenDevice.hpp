#pragma once

#include <optional>
#include <vector>

#include <PluginInterfaces/OpenGLContext.hpp>
#include <PluginInterfaces/RenderPlugin.hpp>

#include "ProgramCache.hpp"

namespace RenderPluginGL
{
/// @brief Records one output's scene commands and presents them on its GL context.
class ScreenDevice final : public GameFramework::IScreenDevice
{
public:
  explicit ScreenDevice(GameFramework::IWindow & window);
  ~ScreenDevice() override;

  GameFramework::Render::Scene2DUPtr AcquireScene2D() override;
  GameFramework::Render::Scene3DUPtr AcquireScene3D() override;
  int GetOwnerId() const noexcept override;
  float GetAspectRatio() const noexcept override;
  bool BeginFrame() override;
  void EndFrame() override;
  void Refresh() override;
  void OnResize(int, int) override {}
  const GameFramework::IWindow & GetWindow() const & noexcept override;

private:
  struct Scene2D;
  struct Scene3D;

  void DrawBackground(const GameFramework::Render::Color3f & color);
  void DrawRectangles();
  void DrawCubes();

  GameFramework::IWindow & m_window;
  GameFramework::IOpenGLContext & m_context;
  GladGLContext m_gl;
  ProgramCache m_programs;
  GLuint m_vao = 0;
  float m_aspectRatio = 1.0f;
  bool m_frameActive = false;
  std::optional<GameFramework::Render::Color3f> m_background;
  GameFramework::Render::Camera m_camera;
  std::vector<GameFramework::Render::Rect2d> m_rectangles;
  std::vector<GameFramework::Render::Cube> m_cubes;
};
} // namespace RenderPluginGL
