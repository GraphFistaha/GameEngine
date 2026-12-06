#pragma once

#ifdef _WIN32
#include <windows.h>
#endif
#include <stdexcept>
#include <string>

#include <GL/gl.h>

#include <PluginInterfaces/OpenGLContext.hpp>

namespace RenderPluginGL
{
inline constexpr GLenum VertexShader = 0x8B31;
inline constexpr GLenum FragmentShader = 0x8B30;
inline constexpr GLenum CompileStatus = 0x8B81;
inline constexpr GLenum LinkStatus = 0x8B82;
inline constexpr GLenum InfoLogLength = 0x8B84;
inline constexpr GLenum MajorVersion = 0x821B;
inline constexpr GLenum MinorVersion = 0x821C;
inline constexpr GLenum ContextProfileMask = 0x9126;
inline constexpr GLint CoreProfileBit = 0x00000001;

/// @brief GL 3.3 entry points loaded with the owning device context current.
struct GLFunctions
{
  explicit GLFunctions(const GameFramework::IOpenGLContext & context)
  {
#define LOAD_GL(name) Load(context, name, "gl" #name)
    LOAD_GL(CreateShader);
    LOAD_GL(ShaderSource);
    LOAD_GL(CompileShader);
    LOAD_GL(GetShaderiv);
    LOAD_GL(GetShaderInfoLog);
    LOAD_GL(DeleteShader);
    LOAD_GL(CreateProgram);
    LOAD_GL(AttachShader);
    LOAD_GL(DetachShader);
    LOAD_GL(LinkProgram);
    LOAD_GL(GetProgramiv);
    LOAD_GL(GetProgramInfoLog);
    LOAD_GL(DeleteProgram);
    LOAD_GL(UseProgram);
    LOAD_GL(GetUniformLocation);
    LOAD_GL(Uniform3fv);
    LOAD_GL(Uniform4f);
    LOAD_GL(UniformMatrix4fv);
    LOAD_GL(GenVertexArrays);
    LOAD_GL(BindVertexArray);
    LOAD_GL(DeleteVertexArrays);
#undef LOAD_GL
  }

  GLuint(APIENTRY * CreateShader)(GLenum);
  void(APIENTRY * ShaderSource)(GLuint, GLsizei, const char * const *, const GLint *);
  void(APIENTRY * CompileShader)(GLuint);
  void(APIENTRY * GetShaderiv)(GLuint, GLenum, GLint *);
  void(APIENTRY * GetShaderInfoLog)(GLuint, GLsizei, GLsizei *, char *);
  void(APIENTRY * DeleteShader)(GLuint);
  GLuint(APIENTRY * CreateProgram)();
  void(APIENTRY * AttachShader)(GLuint, GLuint);
  void(APIENTRY * DetachShader)(GLuint, GLuint);
  void(APIENTRY * LinkProgram)(GLuint);
  void(APIENTRY * GetProgramiv)(GLuint, GLenum, GLint *);
  void(APIENTRY * GetProgramInfoLog)(GLuint, GLsizei, GLsizei *, char *);
  void(APIENTRY * DeleteProgram)(GLuint);
  void(APIENTRY * UseProgram)(GLuint);
  GLint(APIENTRY * GetUniformLocation)(GLuint, const char *);
  void(APIENTRY * Uniform3fv)(GLint, GLsizei, const GLfloat *);
  void(APIENTRY * Uniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat);
  void(APIENTRY * UniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat *);
  void(APIENTRY * GenVertexArrays)(GLsizei, GLuint *);
  void(APIENTRY * BindVertexArray)(GLuint);
  void(APIENTRY * DeleteVertexArrays)(GLsizei, const GLuint *);

private:
  template<typename T>
  static void Load(const GameFramework::IOpenGLContext & context, T & proc, const char * name)
  {
    proc = reinterpret_cast<T>(context.GetProcAddress(name));
    if (!proc)
      throw std::runtime_error(std::string("OpenGL entry point is unavailable: ") + name);
  }
};
} // namespace RenderPluginGL
