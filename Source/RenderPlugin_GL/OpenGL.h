//=========================================
/// \file OpenGL.h
/// \brief Private OpenGL API header for the renderer.
//=========================================
#pragma once

#include <glad/gl.h>

namespace GameFramework
{
struct IOpenGLContext;
}

namespace RenderPluginGL
{
/// Owns one window's entry points. The window must outlive this object.
class OpenGL final : private GladGLContext
{
  using Base = GladGLContext;

public:
  /// Activates and loads the context before scene construction. Throws on failure.
  explicit OpenGL(GameFramework::IOpenGLContext & context);
  /// Clears the active selector after scene teardown.
  ~OpenGL();

  OpenGL(const OpenGL &) = delete;
  OpenGL & operator=(const OpenGL &) = delete;

  /// Checks indirect drawing and vertex-stage storage on this active context.
  bool SupportsIndirectDrawing() const noexcept;

  /// Checks bindless residency and texture upload support for this device.
  bool SupportsBindlessTextures() const noexcept;

  /// Makes this window current on the launcher thread without reloading entry points.
  bool Activate() noexcept;
  /// Returns the active table on the launcher thread, or null when no table is selected.
  static OpenGL * GetActiveOpenGL() noexcept;

#include <OpenGLMembers.generated.inc>

private:
  static OpenGL * s_active;
  GameFramework::IOpenGLContext * m_context;
};
}

#include <OpenGLAliases.generated.h>
