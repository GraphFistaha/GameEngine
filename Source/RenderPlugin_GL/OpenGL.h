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
/// @brief Activates and validates a new window context before it creates any GL objects.
bool InitializeContext(GameFramework::IOpenGLContext & context);

/// @brief Activates an initialized window context for rendering or cleanup on the launcher thread.
bool ActivateContext(GameFramework::IOpenGLContext & context) noexcept;

/// Forgets the device's context before its window can be destroyed.
void ForgetContext(const GameFramework::IOpenGLContext & context) noexcept;
}
