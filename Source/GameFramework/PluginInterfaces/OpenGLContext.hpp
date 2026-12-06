#pragma once

#include <PluginInterfaces/WindowsPlugin.hpp>

namespace GameFramework
{
struct OpenGLContextRequirements
{
  int majorVersion = 3;
  int minorVersion = 3;
  int depthBits = 24;
};

/// @brief Optional renderer contract for a core profile context.
struct IOpenGLContextRequirements
{
  virtual ~IOpenGLContextRequirements() = default;
  virtual OpenGLContextRequirements GetOpenGLContextRequirements() const noexcept = 0;
};

/// @brief Optional window plugin contract for creating a window with a GL context.
struct IOpenGLWindowFactory
{
  virtual ~IOpenGLWindowFactory() = default;
  virtual WindowUPtr NewOpenGLWindow(int id, const std::string & title, int width, int height,
                                     const OpenGLContextRequirements & requirements) = 0;
};

/// @brief Context operations on the launcher thread while the owning window is alive.
struct IOpenGLContext
{
  using Proc = void (*)();

  virtual ~IOpenGLContext() = default;
  virtual bool MakeCurrent() noexcept = 0;
  virtual Proc GetProcAddress(const char * name) const noexcept = 0;
  virtual std::pair<int, int> GetFramebufferSize() const noexcept = 0;
  virtual void SwapBuffers() noexcept = 0;
};
} // namespace GameFramework
