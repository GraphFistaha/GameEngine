#include "Program.hpp"

#include <algorithm>
#include <string>
#include <string_view>
#include <utility>

#include <Assets/AssetCache.hpp>
#include <GameFramework.hpp>
#include <Shaders/GLSLShaderCache.hpp>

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
    {
      destroy(id);
    }
  }
};

//--------------------------------------------
//
// Translate the shared shader stage at the OpenGL boundary.
//
//--------------------------------------------
GLenum ToOpenGLShaderStage(Assets::ShaderStage stage)
{
  switch (stage)
  {
    case Assets::ShaderStage::Vertex:
      return GL_VERTEX_SHADER;
    case Assets::ShaderStage::Fragment:
      return GL_FRAGMENT_SHADER;
    case Assets::ShaderStage::Geometry:
      return GL_GEOMETRY_SHADER;
  }
  return GL_NONE;
}

//--------------------------------------------
//
// Compile the borrowed text while the program retains its source.
//
//--------------------------------------------
GLuint CompileShader(const Assets::GLSLShader & source, const std::filesystem::path & path)
{
  const std::string_view text = source.GetSource();
  if (!std::in_range<GLint>(text.size()))
  {
    Log(LogMessageType::Error, "OpenGL shader exceeds the source length limit: ", path);
    return 0;
  }
  const GLenum stage = ToOpenGLShaderStage(source.GetStage());
  TemporaryObject shader{glCreateShader(stage), glDeleteShader};
  if (!shader.id)
  {
    Log(LogMessageType::Error, "Cannot create OpenGL shader ", path);
    return 0;
  }

  const GLchar * data = text.data();
  const GLint sourceLength = static_cast<GLint>(text.size());
  glShaderSource(shader.id, 1, &data, &sourceLength);
  glCompileShader(shader.id);

  GLint compiled = 0;
  glGetShaderiv(shader.id, GL_COMPILE_STATUS, &compiled);
  if (compiled)
  {
    return std::exchange(shader.id, 0);
  }

  GLint length = 0;
  glGetShaderiv(shader.id, GL_INFO_LOG_LENGTH, &length);
  std::string message(std::max(length, 1), '\0');
  glGetShaderInfoLog(shader.id, static_cast<GLsizei>(message.size()), nullptr, message.data());
  Log(LogMessageType::Error, "OpenGL compilation failed for ", path, ": ", message.c_str());
  return 0;
}
} // namespace

namespace RenderPluginGL
{
Program::~Program()
{
  Release();
}

//--------------------------------------------
//
// Hold the shared source through Link, including a failed attachment in the queue.
//
//--------------------------------------------
Program & Program::AttachShader(const GameFramework::Asset & shader)
{
  if (!m_id)
  {
    Assets::GLSLShaderCache * cache = GetAssetCacheRegistry().Get<Assets::GLSLShaderCache>();
    m_sources.push_back({shader.GetPath(),
                         cache ? cache->Load<Assets::GLSLShader>(&shader, false) : nullptr});
  }
  return *this;
}

Program & Program::AttachShader(const std::filesystem::path & path)
{
  if (!m_id)
  {
    m_sources.push_back({path, Assets::GLSLShader::ReadText(path)});
  }
  return *this;
}

//--------------------------------------------
//
// Consume all attachments and publish a program only after a successful link.
//
//--------------------------------------------
bool Program::Link()
{
  const auto sources = std::exchange(m_sources, {});
  if (m_id || sources.empty())
  {
    return false;
  }

  for (const ShaderSource & source : sources)
  {
    if (!source.shader)
    {
      Log(LogMessageType::Error, "Cannot load OpenGL shader: ", source.path);
      return false;
    }
  }

  TemporaryObject candidate{glCreateProgram(), glDeleteProgram};
  if (!candidate.id)
  {
    Log(LogMessageType::Error, "Cannot create OpenGL program");
    return false;
  }

  std::vector<GLuint> shaders;
  shaders.reserve(sources.size());
  for (const ShaderSource & source : sources)
  {
    TemporaryObject shader{CompileShader(*source.shader, source.path),
                           glDeleteShader};
    if (!shader.id)
    {
      return false;
    }
    glAttachShader(candidate.id, shader.id);
    shaders.push_back(shader.id);
  }

  glLinkProgram(candidate.id);
  for (const GLuint shader : shaders)
  {
    glDetachShader(candidate.id, shader);
  }

  GLint linked = 0;
  glGetProgramiv(candidate.id, GL_LINK_STATUS, &linked);
  if (!linked)
  {
    GLint length = 0;
    glGetProgramiv(candidate.id, GL_INFO_LOG_LENGTH, &length);
    std::string message(std::max(length, 1), '\0');
    glGetProgramInfoLog(candidate.id, static_cast<GLsizei>(message.size()), nullptr,
                         message.data());
    for (const ShaderSource & source : sources)
    {
      Log(LogMessageType::Error, "OpenGL program shader: ", source.path);
    }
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

void Program::Bind() const noexcept
{
  glUseProgram(m_id);
}

GLint Program::UniformLocation(const char * name) const noexcept
{
  return glGetUniformLocation(m_id, name);
}

void Program::Abandon() noexcept
{
  m_id = 0;
}

void Program::Release() noexcept
{
  if (m_id)
  {
    glDeleteProgram(std::exchange(m_id, 0));
  }
}
} // namespace RenderPluginGL
