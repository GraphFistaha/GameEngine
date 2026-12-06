#include "Pipeline.hpp"

#include <stdexcept>
#include <utility>

#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;

const std::filesystem::path ShaderDirectory = "RenderPluginGLData/Shaders";
constexpr auto ShaderRefreshInterval = std::chrono::milliseconds(250);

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
Pipeline::Pipeline(const GladGLContext & gl, const char * vertexShader, const char * fragmentShader,
                   std::filesystem::path material)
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

Pipeline::~Pipeline()
{
  if (m_vao)
    m_gl.DeleteVertexArrays(1, &m_vao);
}

void Pipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void Pipeline::Invalidate() noexcept
{
  m_invalidated = true;
}

bool Pipeline::Bind()
{
  Reload();
  if (!m_program)
    return false;

  m_gl.BindVertexArray(m_vao);
  m_program.Bind();
  return true;
}

void Pipeline::Reload()
{
  const auto now = std::chrono::steady_clock::now();
  if (!m_invalidated || now < m_nextReload)
    return;

  m_invalidated = false;
  m_nextReload = now + ShaderRefreshInterval;

  const auto fragmentPath = m_materialPath.empty() ? m_fragmentPath
                                                   : ReadMaterialFragment(m_materialPath);
  Sources sources{fragmentPath, ReadShader(m_vertexPath), ReadShader(fragmentPath)};
  if (m_lastSources == sources)
    return;

  const auto & current = m_lastSources.emplace(std::move(sources));
  if (current.fragmentPath.empty())
  {
    Log(LogMessageType::Error, "Cannot read OpenGL material ", m_materialPath);
    return;
  }
  if (!current.vertex || !current.fragment)
  {
    Log(LogMessageType::Error,
        "OpenGL shader is missing: ", current.vertex ? current.fragmentPath : m_vertexPath);
    return;
  }

  Program candidate(m_gl);
  candidate.AttachShader(GL_VERTEX_SHADER, m_vertexPath, *current.vertex);
  candidate.AttachShader(GL_FRAGMENT_SHADER, current.fragmentPath, *current.fragment);
  if (!candidate.Link())
    return;

  m_program = std::move(candidate);
  UpdateUniforms(m_program);
}

BackgroundPipeline::BackgroundPipeline(const GladGLContext & gl)
  : Pipeline(gl, "Background.vert", "Background.frag")
{
}

void BackgroundPipeline::UpdateUniforms(const Program & program) noexcept
{
  m_color = program.UniformLocation("uColor");
}

void BackgroundPipeline::Draw(const Render::Color3f & color)
{
  if (!Bind())
    return;

  const auto & gl = GL();
  gl.Disable(GL_DEPTH_TEST);
  gl.Uniform3fv(m_color, 1, color.data());
  gl.DrawArrays(GL_TRIANGLES, 0, 3);
}

Rect2DPipeline::Rect2DPipeline(const GladGLContext & gl)
  : Pipeline(gl, "Rectangle.vert", "Fallback.frag")
{
}

void Rect2DPipeline::UpdateUniforms(const Program & program) noexcept
{
  m_rect = program.UniformLocation("uRect");
}

void Rect2DPipeline::Draw(std::span<const Render::Rect2d> rectangles)
{
  if (rectangles.empty() || !Bind())
    return;

  const auto & gl = GL();
  gl.Disable(GL_DEPTH_TEST);
  for (const auto & rect : rectangles)
  {
    gl.Uniform4f(m_rect, rect.X(), rect.Y(), rect.Width(), rect.Height());
    gl.DrawArrays(GL_TRIANGLES, 0, 6);
  }
}

CubePipeline::CubePipeline(const GladGLContext & gl, std::filesystem::path material)
  : Pipeline(gl, "Cube.vert", "Fallback.frag", std::move(material))
{
}

void CubePipeline::UpdateUniforms(const Program & program) noexcept
{
  m_model = program.UniformLocation("uModel");
  m_view = program.UniformLocation("uView");
  m_projection = program.UniformLocation("uProjection");
}

bool CubePipeline::Draw(const Render::Cube & cube, const Mat4f & view, const Mat4f & projection)
{
  if (!Bind())
    return false;

  const auto & gl = GL();
  gl.Enable(GL_DEPTH_TEST);
  gl.UniformMatrix4fv(m_model, 1, GL_FALSE, cube.GetTransform().m);
  gl.UniformMatrix4fv(m_view, 1, GL_FALSE, view.m);
  gl.UniformMatrix4fv(m_projection, 1, GL_FALSE, projection.m);
  gl.DrawArrays(GL_TRIANGLES, 0, 36);
  return true;
}
} // namespace RenderPluginGL
