#include "ScreenDevice.hpp"

#include "OpenGL.h"

namespace RenderPluginGL
{
using namespace GameFramework;

ScreenDevice::ScreenDevice(IWindow & window, IOpenGLContext & context)
  : m_window(&window)
  , m_context(&context)
{
}

ScreenDevice::~ScreenDevice()
{
  if (ActivateContext(*m_context))
  {
    glUseProgram(0);
    ForgetContext(*m_context);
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
  if (width <= 0 || height <= 0 || !ActivateContext(*m_context))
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
