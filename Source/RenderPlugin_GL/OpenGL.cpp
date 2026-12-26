//=========================================
/// \file OpenGL.cpp
/// \brief Initializes the GL entry points and activates window contexts.
//=========================================
#include "OpenGL.h"

#include <PluginInterfaces/OpenGLContext.hpp>

#ifndef NDEBUG
#include <cstdio>
#include <string_view>
#endif

#ifdef _WIN32
#include <array>
#include <cstddef>
#include <string>
#include <Windows.h>
#endif

namespace
{
using GameFramework::IOpenGLContext;

// The launcher initializes and activates its OpenGL outputs on one thread.
bool entryPointsLoaded = false;

#ifdef _WIN32
constexpr std::array<GLenum, 3> ImplementationNames{GL_VENDOR, GL_RENDERER, GL_VERSION};
std::array<std::string, ImplementationNames.size()> firstImplementation;
int firstPixelFormat = 0;
bool reloadOnActivation = false;

//--------------------------------------------
//
// Selects the reload path when WGL windows use different implementations or formats.
//
//--------------------------------------------
void CheckWglCompatibility(const IOpenGLContext & context)
{
  if (reloadOnActivation)
  {
    return;
  }

  const HDC deviceContext = wglGetCurrentDC();
  const int pixelFormat = deviceContext ? GetPixelFormat(deviceContext) : 0;
  const auto getString = reinterpret_cast<PFNGLGETSTRINGPROC>(context.GetProcAddress("glGetString"));
  if (!pixelFormat || !getString || (entryPointsLoaded && firstPixelFormat != pixelFormat))
  {
    reloadOnActivation = true;
    return;
  }

  // WGL procedure addresses are tied to the implementation and pixel format.
  for (std::size_t index = 0; index < ImplementationNames.size(); ++index)
  {
    const auto * name = reinterpret_cast<const char *>(getString(ImplementationNames[index]));
    if (!name || (entryPointsLoaded && firstImplementation[index] != name))
    {
      reloadOnActivation = true;
      return;
    }
    if (!entryPointsLoaded)
    {
      firstImplementation[index] = name;
    }
  }
  firstPixelFormat = pixelFormat;
}
#endif

//--------------------------------------------
//
// Resolves the core OpenGL entry points for the context that is current.
//
//--------------------------------------------
bool LoadEntryPoints(IOpenGLContext & context) noexcept
{
  const auto resolve = [](void * user, const char * name) -> GLADapiproc
  {
    return static_cast<IOpenGLContext *>(user)->GetProcAddress(name);
  };
  const int version = gladLoadGLUserPtr(resolve, &context);
  entryPointsLoaded = version >= GLAD_MAKE_VERSION(3, 3) && glGetIntegerv;
  return entryPointsLoaded;
}

//--------------------------------------------
//
// Selects loaded entry points for the window after activation.
//
//--------------------------------------------
bool PrepareEntryPoints(IOpenGLContext & context) noexcept
{
#ifdef _WIN32
  if (reloadOnActivation)
  {
    return LoadEntryPoints(context);
  }
#endif
  return entryPointsLoaded || LoadEntryPoints(context);
}

#ifndef NDEBUG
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
// Checks the current context's debug extension support.
//
//--------------------------------------------
bool HasDebugExtension() noexcept
{
  GLint extensionCount = 0;
  glGetIntegerv(GL_NUM_EXTENSIONS, &extensionCount);
  for (GLint index = 0; index < extensionCount; ++index)
  {
    const auto * extension = reinterpret_cast<const char *>(glGetStringi(GL_EXTENSIONS, index));
    if (extension && std::string_view(extension) == "GL_KHR_debug")
    {
      return true;
    }
  }
  return false;
}

//--------------------------------------------
//
// Installs the debug callback for the current context when available.
//
//--------------------------------------------
void EnableDebugOutput(const IOpenGLContext & context, GLint major, GLint minor) noexcept
{
  if (major > 4 || (major == 4 && minor >= 3) || HasDebugExtension())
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
#endif
} // namespace

namespace RenderPluginGL
{
//--------------------------------------------
//
// Initializes and verifies an OpenGL window before constructing its device.
//
//--------------------------------------------
bool InitializeContext(IOpenGLContext & context)
{
  if (!context.MakeCurrent())
  {
    return false;
  }
#ifdef _WIN32
  CheckWglCompatibility(context);
#endif
  if (!PrepareEntryPoints(context))
  {
    return false;
  }

  GLint major = 0;
  GLint minor = 0;
  glGetIntegerv(GL_MAJOR_VERSION, &major);
  glGetIntegerv(GL_MINOR_VERSION, &minor);
  if (major < 3 || (major == 3 && minor < 3))
  {
    return false;
  }

  GLint profile = 0;
  glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  if (!(profile & GL_CONTEXT_CORE_PROFILE_BIT))
  {
    return false;
  }
#ifndef NDEBUG
  EnableDebugOutput(context, major, minor);
#endif
  return true;
}

//--------------------------------------------
//
// Makes the window current and prepares its OpenGL calls.
//
//--------------------------------------------
bool ActivateContext(IOpenGLContext & context) noexcept
{
  return context.MakeCurrent() && PrepareEntryPoints(context);
}
} // namespace RenderPluginGL
