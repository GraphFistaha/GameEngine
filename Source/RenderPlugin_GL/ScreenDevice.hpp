#pragma once

#include <chrono>

#include <PluginInterfaces/OpenGLContext.hpp>
#include <PluginInterfaces/RenderPlugin.hpp>

#include <RenderPlugin_GL/Render2D/Scene2D.hpp>
#include <RenderPlugin_GL/Render3D/Scene3D.hpp>

namespace RenderPluginGL
{
/// @brief Records one output's scene commands and presents them on its GL context.
class ScreenDevice final : public GameFramework::IScreenDevice
{
public:
  explicit ScreenDevice(GameFramework::IWindow & window);
  virtual ~ScreenDevice() override;

  virtual GameFramework::Render::Scene2DUPtr AcquireScene2D() override;
  virtual GameFramework::Render::Scene3DUPtr AcquireScene3D() override;
  virtual int GetOwnerId() const noexcept override;
  virtual float GetAspectRatio() const noexcept override;
  virtual bool BeginFrame() override;
  virtual void EndFrame() override;
  virtual void Refresh() override;
  /// @brief Leaves framebuffer size queries to BeginFrame.
  virtual void OnResize(int, int) override;
  virtual const GameFramework::IWindow & GetWindow() const & noexcept override;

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
