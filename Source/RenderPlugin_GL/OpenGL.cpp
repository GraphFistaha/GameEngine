//=========================================
/// \file OpenGL.cpp
/// \brief Initializes the GL entry points and activates window contexts.
//=========================================
#include "OpenGL.h"

#include <PluginInterfaces/OpenGLContext.hpp>

#include <cstdio>

namespace
{
using GameFramework::IOpenGLContext;

// Only the launcher thread uses GLAD. Its global functions belong to one context at a time.
const IOpenGLContext * loadedContext = nullptr;

//--------------------------------------------
//
// Resolves entry points for the current context. A failed load can partially overwrite GLAD.
//
//--------------------------------------------
int LoadEntryPoints(IOpenGLContext & context) noexcept
{
  loadedContext = nullptr;
  const auto resolve = [](void * user, const char * name) -> GLADapiproc
  {
    return static_cast<IOpenGLContext *>(user)->GetProcAddress(name);
  };
  return gladLoadGLUserPtr(resolve, &context);
}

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

//--------------------------------------------
//
// Enables driver diagnostics through KHR_debug or its core equivalent.
//
//--------------------------------------------
void EnableDebugOutput(const IOpenGLContext & context, int version) noexcept
{
  if (GLAD_GL_KHR_debug || version >= GLAD_MAKE_VERSION(4, 3))
  {
    glad_glDebugMessageCallback = reinterpret_cast<PFNGLDEBUGMESSAGECALLBACKPROC>(
      context.GetProcAddress("glDebugMessageCallback"));
    if (glDebugMessageCallback)
    {
      glEnable(GL_DEBUG_OUTPUT);
      glDebugMessageCallback(LogGLMessage, nullptr);
    }
  }
}
} // namespace

namespace RenderPluginGL
{
//--------------------------------------------
//
// Loads a new context and checks the core profile requested by the window plugin.
//
//--------------------------------------------
bool InitializeContext(IOpenGLContext & context)
{
  loadedContext = nullptr;
  if (!context.MakeCurrent())
  {
    return false;
  }

  const int version = LoadEntryPoints(context);
  if (!version || !glGetIntegerv)
  {
    return false;
  }

  GLint profile = 0;
  glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  if (!(profile & GL_CONTEXT_CORE_PROFILE_BIT))
  {
    return false;
  }

  EnableDebugOutput(context, version);
  loadedContext = &context;
  return true;
}

//--------------------------------------------
//
// Reloads GLAD only when switching to another initialized context.
//
//--------------------------------------------
bool ActivateContext(IOpenGLContext & context) noexcept
{
  if (!context.MakeCurrent())
  {
    loadedContext = nullptr;
    return false;
  }
  if (loadedContext != &context)
  {
    if (!LoadEntryPoints(context) || !glGetIntegerv)
    {
      return false;
    }
    loadedContext = &context;
  }
  return true;
}

//--------------------------------------------
//
// Clears the cached identity without disturbing the current context during scene teardown.
//
//--------------------------------------------
void ForgetContext(const IOpenGLContext & context) noexcept
{
  if (loadedContext == &context)
  {
    loadedContext = nullptr;
  }
}
} // namespace RenderPluginGL
