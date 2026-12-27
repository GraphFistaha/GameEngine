#include "ScreenDevice.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

ScreenDevice::ScreenDevice(IWindow & window, IOpenGLContext & context, std::unique_ptr<OpenGL> gl)
  : m_window(&window)
  , m_context(&context)
  , m_openGL(std::move(gl))
{
}

ScreenDevice::~ScreenDevice()
{
  if (m_openGL->Activate())
  {
    glUseProgram(0);
    return;
  }

  m_scene3D.Abandon();
  m_scene2D.Abandon();
}

Render::Scene2DUPtr ScreenDevice::AcquireScene2D()
{
  if (!m_frameActive)
    return {};
  return m_scene2D.Acquire();
}

Render::Scene3DUPtr ScreenDevice::AcquireScene3D()
{
  if (!m_frameActive)
    return {};
  return m_scene3D.Acquire();
}

int ScreenDevice::GetOwnerId() const noexcept
{
  return m_window->GetId();
}

float ScreenDevice::GetAspectRatio() const noexcept
{
  return m_aspectRatio;
}

const IWindow & ScreenDevice::GetWindow() const & noexcept
{
  return *m_window;
}

bool ScreenDevice::BeginFrame()
{
  const auto [width, height] = m_context->GetFramebufferSize();
  if (width <= 0 || height <= 0 || !m_openGL->Activate())
  {
    return false;
  }

  m_aspectRatio = static_cast<float>(width) / static_cast<float>(height);
  m_frameActive = true;
  m_scene2D.BeginFrame();
  m_scene3D.BeginFrame();
  glViewport(0, 0, width, height);
  return true;
}

void ScreenDevice::EndFrame()
{
  m_frameActive = false;
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  m_scene2D.Draw();
  m_scene3D.Draw();
  m_context->SwapBuffers();
}

void ScreenDevice::Refresh()
{
}
} // namespace RenderPluginGL
