#include "ProgramCache.hpp"

#include <algorithm>
#include <span>
#include <string>
#include <utility>

#include <GameFramework.hpp>

namespace
{
using namespace RenderPluginGL;
using namespace GameFramework;

const std::filesystem::path ShaderDirectory = "RenderPluginGLData/Shaders";

std::filesystem::path VertexPath(Primitive primitive)
{
  switch (primitive)
  {
    case Primitive::Background:
      return ShaderDirectory / "Background.vert";
    case Primitive::Rectangle:
      return ShaderDirectory / "Rectangle.vert";
    case Primitive::Cube:
      return ShaderDirectory / "Cube.vert";
  }
  return {};
}

std::filesystem::path MaterialFragment(const std::filesystem::path & material)
{
  auto file = GetFileManager().OpenReadText(material);
  std::wstring source;
  if (!file || !file->ReadLine(source))
  {
    Log(LogMessageType::Error, "Cannot read OpenGL material ", material);
    return {};
  }

  std::filesystem::path variant(source);
  variant.replace_extension(".gl.frag");
  return variant;
}

/// @brief Deletes an intermediate shader or program if compilation fails.
struct TemporaryObject
{
  GLuint id;
  PFNGLDELETESHADERPROC destroy;

  ~TemporaryObject()
  {
    if (id)
      destroy(id);
  }
};

std::optional<std::string> ReadShader(const std::filesystem::path & path)
{
  auto file = GetFileManager().OpenReadBinary(path);
  if (!file)
    return std::nullopt;

  std::string source(file->Size(), '\0');
  source.resize(file->Read(std::as_writable_bytes(std::span(source.data(), source.size()))));
  if (source.starts_with("\xEF\xBB\xBF"))
    source.erase(0, 3);

  return source;
}

GLuint Compile(const GladGLContext & gl, const std::filesystem::path & path,
               const std::string & source, GLenum stage)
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

Program Link(const GladGLContext & gl, const std::filesystem::path & vertexPath,
             const std::string & vertexSource, const std::filesystem::path & fragmentPath,
             const std::string & fragmentSource)
{
  TemporaryObject vertex{Compile(gl, vertexPath, vertexSource, GL_VERTEX_SHADER), gl.DeleteShader};
  TemporaryObject fragment{Compile(gl, fragmentPath, fragmentSource, GL_FRAGMENT_SHADER),
                           gl.DeleteShader};
  if (!vertex.id || !fragment.id)
    return {};

  TemporaryObject program{gl.CreateProgram(), gl.DeleteProgram};
  if (!program.id)
  {
    Log(LogMessageType::Error, "Cannot create OpenGL program for ", fragmentPath);
    return {};
  }
  gl.AttachShader(program.id, vertex.id);
  gl.AttachShader(program.id, fragment.id);
  gl.LinkProgram(program.id);
  gl.DetachShader(program.id, vertex.id);
  gl.DetachShader(program.id, fragment.id);

  GLint linked = 0;
  gl.GetProgramiv(program.id, GL_LINK_STATUS, &linked);
  if (linked)
  {
    const auto id = std::exchange(program.id, 0);
    return {id,
            gl.GetUniformLocation(id, "uColor"),
            gl.GetUniformLocation(id, "uRect"),
            gl.GetUniformLocation(id, "uModel"),
            gl.GetUniformLocation(id, "uView"),
            gl.GetUniformLocation(id, "uProjection")};
  }

  GLint length = 0;
  gl.GetProgramiv(program.id, GL_INFO_LOG_LENGTH, &length);
  std::string message(std::max(length, 1), '\0');
  gl.GetProgramInfoLog(program.id, static_cast<GLsizei>(message.size()), nullptr, message.data());
  Log(LogMessageType::Error, "OpenGL link failed for ", vertexPath, " and ", fragmentPath, ": ",
      message.c_str());
  return {};
}
} // namespace

namespace RenderPluginGL
{
ProgramCache::ProgramCache(const GladGLContext & gl) noexcept
  : m_gl(gl)
{
}

const Program & ProgramCache::Get(Primitive primitive, const std::filesystem::path & material)
{
  if (material.empty())
  {
    const auto fragment = primitive == Primitive::Background ? "Background.frag" : "Fallback.frag";
    return GetBuiltin(primitive, ShaderDirectory / fragment);
  }

  auto & entry = m_materials[{primitive, material}];
  if (entry.dirty)
    Update(entry, primitive, MaterialFragment(material));
  if (entry.program.id)
    return entry.program;
  return GetBuiltin(primitive, ShaderDirectory / "Fallback.frag");
}

const Program & ProgramCache::GetBuiltin(Primitive primitive,
                                         const std::filesystem::path & fragment)
{
  auto & entry = m_builtins[{primitive, fragment}];
  if (entry.dirty)
    Update(entry, primitive, fragment);
  return entry.program;
}

void ProgramCache::Update(Entry & entry, Primitive primitive,
                          const std::filesystem::path & fragment)
{
  entry.dirty = false;
  if (fragment.empty())
    return;

  const auto vertexPath = VertexPath(primitive);
  auto vertexSource = ReadShader(vertexPath);
  auto fragmentSource = ReadShader(fragment);
  if (entry.lastFragmentPath == fragment && entry.lastVertexSource == vertexSource &&
      entry.lastFragmentSource == fragmentSource)
    return;

  entry.lastFragmentPath = fragment;
  entry.lastVertexSource = std::move(vertexSource);
  entry.lastFragmentSource = std::move(fragmentSource);
  if (!entry.lastVertexSource || !entry.lastFragmentSource)
  {
    Log(LogMessageType::Error,
        "OpenGL shader is missing: ", entry.lastVertexSource ? fragment : vertexPath);
    return;
  }

  const auto replacement =
    Link(m_gl, vertexPath, *entry.lastVertexSource, fragment, *entry.lastFragmentSource);
  if (replacement.id)
  {
    if (entry.program.id)
      m_gl.DeleteProgram(entry.program.id);
    entry.program = replacement;
  }
}

void ProgramCache::Invalidate() noexcept
{
  m_refreshRequested = true;
}

void ProgramCache::ProcessRefresh() noexcept
{
  const auto now = std::chrono::steady_clock::now();
  if (!m_refreshRequested || now < m_nextRefresh)
    return;

  constexpr auto refreshInterval = std::chrono::milliseconds(250);
  m_nextRefresh = now + refreshInterval;
  m_refreshRequested = false;
  for (auto & [key, entry] : m_builtins)
    entry.dirty = true;
  for (auto & [key, entry] : m_materials)
    entry.dirty = true;
}

void ProgramCache::Release() noexcept
{
  for (const auto & [key, entry] : m_builtins)
    if (entry.program.id)
      m_gl.DeleteProgram(entry.program.id);
  for (const auto & [key, entry] : m_materials)
    if (entry.program.id)
      m_gl.DeleteProgram(entry.program.id);
}
} // namespace RenderPluginGL
