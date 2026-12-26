#include "ScreenDevice.hpp"

#include <cstdio>
#include <stdexcept>
#include <string>

#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;

#ifndef NDEBUG
void GLAD_API_PTR LogGLMessage(GLenum, GLenum type, GLuint id, GLenum, GLsizei,
                               const char * message, const void *) noexcept
{
  if (type == GL_DEBUG_TYPE_ERROR)
    std::fprintf(stderr, "OpenGL debug error %u: %s\n", id, message);
}

void EnableDebugOutput(int version)
{
  if (glDebugMessageCallback && (version >= GLAD_MAKE_VERSION(4, 3) || GLAD_GL_KHR_debug))
  {
    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageCallback(LogGLMessage, nullptr);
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

/// @brief Loads the generated GL entry points for the current context.
int LoadEntryPoints(IOpenGLContext & context) noexcept
{
  const auto resolve = [](void * user, const char * name) -> GLADapiproc
  {
    return static_cast<IOpenGLContext *>(user)->GetProcAddress(name);
  };
  return gladLoadGLUserPtr(resolve, &context);
}

/// @brief Validates and configures the context before creating any GL resources.
RenderPluginGL::GladGLContext LoadContext(IOpenGLContext & context, int windowId)
{
  const int version = LoadEntryPoints(context);
  if (!version)
    throw std::runtime_error("Cannot load OpenGL functions for window " + std::to_string(windowId));

  GLint profile = 0;
  if (version >= GLAD_MAKE_VERSION(3, 3) && glGetIntegerv)
  {
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  }
  if (!(profile & GL_CONTEXT_CORE_PROFILE_BIT))
    throw std::runtime_error("Window " + std::to_string(windowId) + " needs OpenGL 3.3 core");

#ifndef NDEBUG
  EnableDebugOutput(version);
#endif
  return nullptr;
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
  if (m_context.MakeCurrent() && LoadEntryPoints(m_context) >= GLAD_MAKE_VERSION(3, 3))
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
  if (width <= 0 || height <= 0 || !m_context.MakeCurrent() ||
      LoadEntryPoints(m_context) < GLAD_MAKE_VERSION(3, 3))
    return false;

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
  m_context.SwapBuffers();
}

void ScreenDevice::Refresh()
{
}
} // namespace RenderPluginGL
