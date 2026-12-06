#pragma once

#include <chrono>

#include <PluginInterfaces/OpenGLContext.hpp>
#include <PluginInterfaces/RenderPlugin.hpp>

#include "Render2D/Scene2D.hpp"
#include "Render3D/Scene3D.hpp"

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
  /// @brief Coalesces refresh requests and reloads shaders with this device's GL context current.
  void RefreshShaders();

  GameFramework::IWindow & m_window;
  GameFramework::IOpenGLContext & m_context;
  GladGLContext m_gl;
  Scene2D m_scene2D;
  Scene3D m_scene3D;
  float m_aspectRatio = 1.0f;
  bool m_frameActive = false;
  bool m_refreshRequested = false;
  std::chrono::steady_clock::time_point m_nextRefresh{};
};
} // namespace RenderPluginGL
