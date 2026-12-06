#include "PipelineResources.hpp"

#include <span>
#include <stdexcept>
#include <utility>

#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;

const std::filesystem::path ShaderDirectory = "RenderPluginGLData/Shaders";
constexpr auto ShaderRefreshInterval = std::chrono::milliseconds(250);

/// @brief Resolves a material's fragment reference to the GL shader variant.
std::filesystem::path ReadMaterialFragment(const std::filesystem::path & material)
{
  const auto file = GetFileManager().OpenReadText(material);
  std::wstring source;
  if (!file || !file->ReadLine(source))
    return {};

  std::filesystem::path variant(source);
  variant.replace_extension(".gl.frag");
  return variant;
}

/// @brief Reads GLSL from the virtual file system and strips a UTF-8 BOM.
std::optional<std::string> ReadShader(const std::filesystem::path & path)
{
  if (path.empty())
    return std::nullopt;
  const auto file = GetFileManager().OpenReadBinary(path);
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
PipelineResources::PipelineResources(const GladGLContext & gl, const char * vertexShader,
                                     const char * fragmentShader, std::filesystem::path material)
  : m_gl(gl)
  , m_vertexPath(ShaderDirectory / vertexShader)
  , m_fragmentPath(ShaderDirectory / fragmentShader)
  , m_materialPath(std::move(material))
  , m_program(gl)
{
  m_gl.GenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for " + m_vertexPath.string());
}

PipelineResources::~PipelineResources()
{
  if (m_vao)
    m_gl.DeleteVertexArrays(1, &m_vao);
}

void PipelineResources::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void PipelineResources::Invalidate() noexcept
{
  m_invalidated = true;
}

PipelineResources::BindResult PipelineResources::Bind()
{
  const bool relinked = Reload();
  if (!m_program)
    return BindResult::Unavailable;

  m_gl.BindVertexArray(m_vao);
  m_program.Bind();
  return relinked ? BindResult::Relinked : BindResult::Bound;
}

bool PipelineResources::Reload()
{
  const auto now = std::chrono::steady_clock::now();
  if (!m_invalidated || now < m_nextReload)
    return false;

  m_invalidated = false;
  m_nextReload = now + ShaderRefreshInterval;

  const auto fragmentPath = m_materialPath.empty() ? m_fragmentPath
                                                   : ReadMaterialFragment(m_materialPath);
  Sources sources{fragmentPath, ReadShader(m_vertexPath), ReadShader(fragmentPath)};
  if (m_lastSources == sources)
    return false;

  const auto & current = m_lastSources.emplace(std::move(sources));
  if (current.fragmentPath.empty())
  {
    Log(LogMessageType::Error, "Cannot read OpenGL material ", m_materialPath);
    return false;
  }
  if (!current.vertex || !current.fragment)
  {
    Log(LogMessageType::Error,
        "OpenGL shader is missing: ", current.vertex ? current.fragmentPath : m_vertexPath);
    return false;
  }

  Program candidate(m_gl);
  candidate.AttachShader(GL_VERTEX_SHADER, m_vertexPath, *current.vertex);
  candidate.AttachShader(GL_FRAGMENT_SHADER, current.fragmentPath, *current.fragment);
  if (!candidate.Link())
    return false;

  m_program = std::move(candidate);
  return true;
}
} // namespace RenderPluginGL
