//=========================================
/// \file OpenGL.h
/// \brief Private OpenGL API header for the renderer.
//=========================================
#pragma once

#include <glad/gl.h>

namespace RenderPluginGL
{
// Temporary constructor tag while the scenes and pipelines migrate to global GL calls.
using GladGLContext = decltype(nullptr);
}
