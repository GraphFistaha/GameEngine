#include "ScreenDevice.hpp"

#include <cstdio>
#include <stdexcept>
#include <string>

#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;

constexpr auto ShaderRefreshInterval = std::chrono::milliseconds(250);

#ifndef NDEBUG
void GLAD_API_PTR LogGLMessage(GLenum, GLenum type, GLuint id, GLenum, GLsizei,
                               const char * message, const void *) noexcept
{
  if (type == GL_DEBUG_TYPE_ERROR)
    std::fprintf(stderr, "OpenGL debug error %u: %s\n", id, message);
}

void EnableDebugOutput(const GladGLContext & gl, int version)
{
  if (gl.DebugMessageCallback && (version >= GLAD_MAKE_VERSION(4, 3) || gl.KHR_debug))
  {
    gl.Enable(GL_DEBUG_OUTPUT);
    gl.DebugMessageCallback(LogGLMessage, nullptr);
  }
}
#endif

IOpenGLContext & ActivateContext(IWindow & window)
{
  auto * context = dynamic_cast<IOpenGLContext *>(&window);
  if (!context || !context->MakeCurrent())
    throw std::runtime_error("Cannot activate OpenGL context for window " +
                             std::to_string(window.GetId()));
  return *context;
}

/// @brief Loads the dispatch table while the owning window's GL context is current.
GladGLContext LoadContext(IOpenGLContext & context, int windowId)
{
  GladGLContext gl{};
  const auto resolve = [](void * user, const char * name) -> GLADapiproc
  {
    return static_cast<IOpenGLContext *>(user)->GetProcAddress(name);
  };
  const int version = gladLoadGLContextUserPtr(&gl, resolve, &context);
  if (!version)
    throw std::runtime_error("Cannot load OpenGL functions for window " + std::to_string(windowId));

  GLint profile = 0;
  if (version >= GLAD_MAKE_VERSION(3, 3) && gl.GetIntegerv)
    gl.GetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  if (!(profile & GL_CONTEXT_CORE_PROFILE_BIT))
    throw std::runtime_error("Window " + std::to_string(windowId) + " needs OpenGL 3.3 core");

#ifndef NDEBUG
  EnableDebugOutput(gl, version);
#endif
  return gl;
}

} // namespace

namespace RenderPluginGL
{
ScreenDevice::ScreenDevice(IWindow & window)
  : m_window(window)
  , m_context(ActivateContext(window))
  , m_gl(LoadContext(m_context, window.GetId()))
  , m_scene2D(m_gl)
  , m_scene3D(m_gl)
{
}

ScreenDevice::~ScreenDevice()
{
  if (m_context.MakeCurrent())
  {
    m_gl.UseProgram(0);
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

void ScreenDevice::OnResize(int, int)
{
}

Render::Scene3DUPtr ScreenDevice::AcquireScene3D()
{
  if (!m_frameActive)
    return {};
  return m_scene3D.Acquire();
}

int ScreenDevice::GetOwnerId() const noexcept
{
  return m_window.GetId();
}

float ScreenDevice::GetAspectRatio() const noexcept
{
  return m_aspectRatio;
}

const IWindow & ScreenDevice::GetWindow() const & noexcept
{
  return m_window;
}

bool ScreenDevice::BeginFrame()
{
  const auto [width, height] = m_context.GetFramebufferSize();
  if (width <= 0 || height <= 0 || !m_context.MakeCurrent())
    return false;

  RefreshShaders();
  m_aspectRatio = static_cast<float>(width) / static_cast<float>(height);
  m_frameActive = true;
  m_scene2D.BeginFrame();
  m_scene3D.BeginFrame();
  m_gl.Viewport(0, 0, width, height);
  return true;
}

void ScreenDevice::EndFrame()
{
  m_frameActive = false;
  m_gl.ClearColor(0, 0, 0, 1);
  m_gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  m_scene2D.Draw();
  m_scene3D.Draw();
  m_context.SwapBuffers();
}

void ScreenDevice::Refresh()
{
  m_refreshRequested = true;
}

void ScreenDevice::RefreshShaders()
{
  if (!m_refreshRequested)
    return;
  const auto now = std::chrono::steady_clock::now();
  if (now < m_nextRefresh)
    return;

  m_refreshRequested = false;
  m_nextRefresh = now + ShaderRefreshInterval;
  m_scene2D.Invalidate();
  m_scene3D.Invalidate();
}
} // namespace RenderPluginGL
