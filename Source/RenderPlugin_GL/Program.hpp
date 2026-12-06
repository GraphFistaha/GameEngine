#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include <glad/gl.h>

namespace RenderPluginGL
{
/// @brief Owns a linked program. GL operations require its context to be current.
class Program
{
public:
  explicit Program(const GladGLContext & gl) noexcept;
  Program(Program && other) noexcept;
  Program & operator=(Program && other) noexcept;
  ~Program();

  void AttachShader(GLenum stage, const std::filesystem::path & path, const std::string & source);
  bool Link();
  explicit operator bool() const noexcept { return m_id != 0; }
  void Bind() const noexcept;
  GLint UniformLocation(const char * name) const noexcept;
  void Abandon() noexcept;

private:
  struct ShaderSource
  {
    GLenum stage;
    std::filesystem::path path;
    std::string text;
  };

  void Release() noexcept;

  const GladGLContext * m_gl;
  GLuint m_id = 0;
  std::vector<ShaderSource> m_sources;
};
} // namespace RenderPluginGL
