#include "Program.hpp"

#include <algorithm>
#include <span>
#include <utility>

#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;

struct TemporaryObject
{
  GLuint id;
  PFNGLDELETESHADERPROC destroy;

  /// @brief Releases the temporary GL object unless ownership was transferred.
  ~TemporaryObject()
  {
    if (id)
      destroy(id);
  }
};

/// @brief Identifies the OpenGL 3.3 stage from the shader file extension.
GLenum ShaderStage(const std::filesystem::path & path)
{
  const auto extension = path.extension();
  if (extension == ".vert")
    return GL_VERTEX_SHADER;
  if (extension == ".frag")
    return GL_FRAGMENT_SHADER;
  if (extension == ".geom")
    return GL_GEOMETRY_SHADER;
  return GL_NONE;
}

/// @brief Compiles one shader stage and reports failures against its source path.
GLuint CompileShader(const GladGLContext & gl, GLenum stage, const std::filesystem::path & path,
                     const std::string & source)
{
  TemporaryObject shader{gl.CreateShader(stage), gl.DeleteShader};
  if (!shader.id)
  {
    Log(LogMessageType::Error, "Cannot create OpenGL shader ", path);
    return 0;
  }

  const char * text = source.c_str();
  gl.ShaderSource(shader.id, 1, &text, nullptr);
  gl.CompileShader(shader.id);

  GLint compiled = 0;
  gl.GetShaderiv(shader.id, GL_COMPILE_STATUS, &compiled);
  if (compiled)
    return std::exchange(shader.id, 0);

  GLint length = 0;
  gl.GetShaderiv(shader.id, GL_INFO_LOG_LENGTH, &length);
  std::string message(std::max(length, 1), '\0');
  gl.GetShaderInfoLog(shader.id, static_cast<GLsizei>(message.size()), nullptr, message.data());
  Log(LogMessageType::Error, "OpenGL compilation failed for ", path, ": ", message.c_str());
  return 0;
}
} // namespace

namespace RenderPluginGL
{
Program::Program(const GladGLContext & gl) noexcept
  : m_gl(&gl)
{
}

Program::Program(Program && other) noexcept
  : m_gl(other.m_gl)
  , m_id(std::exchange(other.m_id, 0))
  , m_sources(std::move(other.m_sources))
{
}

Program & Program::operator=(Program && other) noexcept
{
  if (this != &other)
  {
    Release();
    m_gl = other.m_gl;
    m_id = std::exchange(other.m_id, 0);
    m_sources = std::move(other.m_sources);
  }
  return *this;
}

Program::~Program()
{
  Release();
}

Program & Program::AttachShader(const std::filesystem::path & path)
{
  if (m_id)
    return *this;

  ShaderSource source{ShaderStage(path), path, std::nullopt};
  if (const auto file = GetFileManager().OpenReadBinary(path))
  {
    auto & text = source.text.emplace(file->Size(), '\0');
    text.resize(file->Read(std::as_writable_bytes(std::span(text.data(), text.size()))));
    if (text.starts_with("\xEF\xBB\xBF"))
      text.erase(0, 3);
  }
  m_sources.push_back(std::move(source));
  return *this;
}

bool Program::Link()
{
  const auto sources = std::exchange(m_sources, {});
  if (m_id || sources.empty())
    return false;

  for (const auto & source : sources)
  {
    if (source.stage == GL_NONE)
    {
      Log(LogMessageType::Error, "Unsupported OpenGL shader extension: ", source.path);
      return false;
    }
    if (!source.text)
    {
      Log(LogMessageType::Error, "OpenGL shader is missing: ", source.path);
      return false;
    }
  }

  const auto & gl = *m_gl;
  TemporaryObject candidate{gl.CreateProgram(), gl.DeleteProgram};
  if (!candidate.id)
  {
    Log(LogMessageType::Error, "Cannot create OpenGL program");
    return false;
  }

  std::vector<GLuint> shaders;
  shaders.reserve(sources.size());
  for (const auto & source : sources)
  {
    TemporaryObject shader{CompileShader(gl, source.stage, source.path, *source.text),
                           gl.DeleteShader};
    if (!shader.id)
      return false;
    gl.AttachShader(candidate.id, shader.id);
    shaders.push_back(shader.id);
  }

  gl.LinkProgram(candidate.id);
  for (const auto shader : shaders)
    gl.DetachShader(candidate.id, shader);

  GLint linked = 0;
  gl.GetProgramiv(candidate.id, GL_LINK_STATUS, &linked);
  if (!linked)
  {
    GLint length = 0;
    gl.GetProgramiv(candidate.id, GL_INFO_LOG_LENGTH, &length);
    std::string message(std::max(length, 1), '\0');
    gl.GetProgramInfoLog(candidate.id, static_cast<GLsizei>(message.size()), nullptr,
                         message.data());
    for (const auto & source : sources)
      Log(LogMessageType::Error, "OpenGL program shader: ", source.path);
    Log(LogMessageType::Error, "OpenGL link failed: ", message.c_str());
    return false;
  }

  m_id = std::exchange(candidate.id, 0);
  return true;
}

Program::operator bool() const noexcept
{
  return m_id != 0;
}

bool Program::IsLinkedFor(const GladGLContext & gl) const noexcept
{
  return m_gl == &gl && m_id != 0;
}

void Program::Bind() const noexcept
{
  m_gl->UseProgram(m_id);
}

GLint Program::UniformLocation(const char * name) const noexcept
{
  return m_gl->GetUniformLocation(m_id, name);
}

void Program::Abandon() noexcept
{
  m_id = 0;
}

void Program::Release() noexcept
{
  if (m_id)
    m_gl->DeleteProgram(std::exchange(m_id, 0));
}
} // namespace RenderPluginGL
