//=========================================
/// \file OpenGL.cpp
/// \brief Initializes the GL entry points and activates window contexts.
//=========================================
#include "OpenGL.h"

#include <PluginInterfaces/OpenGLContext.hpp>

#include <cstdio>
#include <stdexcept>

namespace
{
//--------------------------------------------
//
// Reports OpenGL errors from the driver.
//
//--------------------------------------------
void GLAD_API_PTR LogGLMessage(GLenum, GLenum type, GLuint id, GLenum, GLsizei,
                               const char * message, const void *) noexcept
{
  if (type == GL_DEBUG_TYPE_ERROR)
  {
    std::fprintf(stderr, "OpenGL debug error %u: %s\n", id, message);
  }
}

} // namespace

namespace RenderPluginGL
{
OpenGL * OpenGL::s_active = nullptr;

//--------------------------------------------
//
// Resolves this window's entry points once and publishes them after successful initialization.
//
//--------------------------------------------
OpenGL::OpenGL(GameFramework::IOpenGLContext & context)
  : Base{}
  , m_context(&context)
{
  s_active = nullptr;
  if (!context.MakeCurrent())
  {
    throw std::runtime_error("Cannot activate OpenGL context");
  }

  const auto resolve = [](void * user, const char * name) -> GLADapiproc
  {
    return static_cast<GameFramework::IOpenGLContext *>(user)->GetProcAddress(name);
  };
  const int version = gladLoadGLContextUserPtr(this, resolve, &context);
  if (!version || !GetIntegerv)
  {
    throw std::runtime_error("Cannot load OpenGL entry points");
  }

  GLint profile = 0;
  GetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  if (!(profile & GL_CONTEXT_CORE_PROFILE_BIT))
  {
    throw std::runtime_error("OpenGL context lacks the core profile");
  }

  // A core driver can provide debug output without advertising KHR_debug.
  if (!KHR_debug && version >= GLAD_MAKE_VERSION(4, 3))
  {
    DebugMessageCallback = reinterpret_cast<PFNGLDEBUGMESSAGECALLBACKPROC>(
      context.GetProcAddress("glDebugMessageCallback"));
  }
  if (DebugMessageCallback)
  {
    Enable(GL_DEBUG_OUTPUT);
    DebugMessageCallback(LogGLMessage, nullptr);
  }
  s_active = this;
}

//--------------------------------------------
//
// Leaves another window's active table untouched.
//
//--------------------------------------------
OpenGL::~OpenGL()
{
  if (s_active == this)
  {
    s_active = nullptr;
  }
}

//--------------------------------------------
//
// Selects the window and its already loaded functions together.
//
//--------------------------------------------
bool OpenGL::Activate() noexcept
{
  s_active = m_context && m_context->MakeCurrent() ? this : nullptr;
  return s_active != nullptr;
}

//--------------------------------------------
//
// Supplies the selected instance to the generated OpenGL aliases.
//
//--------------------------------------------
OpenGL * OpenGL::GetActiveOpenGL() noexcept
{
  return s_active;
}
} // namespace RenderPluginGL
