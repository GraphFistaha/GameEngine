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

} // namespace

namespace RenderPluginGL
{
ProgramCache::ProgramCache(const GladGLContext & gl) noexcept
  : m_gl(gl)
{
}

const CachedProgram & ProgramCache::Get(Primitive primitive, const std::filesystem::path & material)
{
  if (material.empty())
  {
    const auto fragment = primitive == Primitive::Background ? "Background.frag" : "Fallback.frag";
    return GetBuiltin(primitive, ShaderDirectory / fragment);
  }

  auto & entry = m_materials[{primitive, material}];
  if (entry.dirty)
    Update(entry, primitive, MaterialFragment(material));
  if (entry.program.program)
    return entry.program;
  return GetBuiltin(primitive, ShaderDirectory / "Fallback.frag");
}

const CachedProgram & ProgramCache::GetBuiltin(Primitive primitive,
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

  auto replacement = std::make_unique<Program>(m_gl);
  replacement->AttachShader(GL_VERTEX_SHADER, vertexPath, *entry.lastVertexSource);
  replacement->AttachShader(GL_FRAGMENT_SHADER, fragment, *entry.lastFragmentSource);
  if (!replacement->Link())
    return;

  entry.program.color = replacement->UniformLocation("uColor");
  entry.program.rect = replacement->UniformLocation("uRect");
  entry.program.model = replacement->UniformLocation("uModel");
  entry.program.view = replacement->UniformLocation("uView");
  entry.program.projection = replacement->UniformLocation("uProjection");
  entry.program.program = std::move(replacement);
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

void ProgramCache::Release(bool contextCurrent) noexcept
{
  if (!contextCurrent)
  {
    for (auto * entries : {&m_builtins, &m_materials})
      for (auto & [key, entry] : *entries)
        if (entry.program.program)
          entry.program.program->Abandon();
  }
  m_builtins.clear();
  m_materials.clear();
}
} // namespace RenderPluginGL
