//=========================================
/// \file OpenGL.cpp
/// \brief Initializes the GL entry points and activates window contexts.
//=========================================
#include "OpenGL.h"

#include <cstdio>
#include <stdexcept>

#include <PluginInterfaces/OpenGLContext.hpp>
#include <Textures/MaterialData.hpp>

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
// Validate the commands and shader storage required before constructing scenes.
//
//--------------------------------------------
bool OpenGL::SupportsIndirectDrawing() const noexcept
{
  if (!VERSION_4_3 || !ARB_shader_draw_parameters || !MultiDrawElementsIndirect || !GetInteger64v ||
      !GetBufferParameteri64v || !GetBufferParameteriv || !BindBufferBase || !BufferData ||
      !BufferSubData || !GenVertexArrays || !BindVertexArray || !DeleteVertexArrays ||
      !GenBuffers || !BindBuffer || !DeleteBuffers || !VertexAttribPointer ||
      !EnableVertexAttribArray)
  {
    std::fputs("OpenGL 4.3 core with GL_ARB_shader_draw_parameters and indirect drawing required\n",
               stderr);
    return false;
  }

  GLint blocks = 0;
  GLint64 bytes = 0;
  GetIntegerv(GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS, &blocks);
  GetInteger64v(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, &bytes);
  if (blocks < 1 || bytes < static_cast<GLint64>(sizeof(InstanceData)))
  {
    std::fputs("Vertex shader storage for at least one instance required\n", stderr);
    return false;
  }
  return true;
}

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
  s_active = m_context->MakeCurrent() ? this : nullptr;
  return s_active != nullptr;
}

//--------------------------------------------
//
// Bindless materials are optional on the OpenGL 4.3 baseline.
//
//--------------------------------------------
bool OpenGL::SupportsBindlessTextures() const noexcept
{
  return ARB_bindless_texture && GetTextureSamplerHandleARB && MakeTextureHandleResidentARB &&
         MakeTextureHandleNonResidentARB && IsTextureHandleResidentARB && GetError && GetIntegerv &&
         Finish && GenTextures && DeleteTextures && BindTexture && TexStorage2D && GenSamplers &&
         DeleteSamplers && SamplerParameteri && PixelStorei && BindBuffer && TexSubImage2D;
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
