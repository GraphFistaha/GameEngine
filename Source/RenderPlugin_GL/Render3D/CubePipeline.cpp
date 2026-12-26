#include "CubePipeline.hpp"

#include <stdexcept>
#include <utility>

#include <GameFramework.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

CubePipeline::CubePipeline(const GladGLContext & gl, std::filesystem::path material)
  : m_gl(gl)
  , m_program(gl)
  , m_materialPath(std::move(material))
{
  InitShaders();
  glGenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for CubePipeline");
}

CubePipeline::~CubePipeline()
{
  if (m_vao)
    glDeleteVertexArrays(1, &m_vao);
}

void CubePipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void CubePipeline::InitShaders()
{
  std::filesystem::path fragment = "RenderPluginGLData/Shaders/Fallback.frag";
  if (!m_materialPath.empty())
  {
    const auto file = GetFileManager().OpenReadText(m_materialPath);
    std::wstring source;
    if (!file || !file->ReadLine(source))
    {
      Log(LogMessageType::Error, "Cannot read OpenGL material ", m_materialPath);
      return;
    }
    fragment = source;
    fragment.replace_extension(".gl.frag");
  }

  if (!m_program.AttachShader("RenderPluginGLData/Shaders/Cube.vert").AttachShader(fragment).Link())
  {
    return;
  }

  m_model = m_program.UniformLocation("uModel");
  m_view = m_program.UniformLocation("uView");
  m_projection = m_program.UniformLocation("uProjection");
}

bool CubePipeline::Draw(const Render::Cube & cube, const Mat4f & view, const Mat4f & projection)
{
  if (!m_program)
    return false;

  glBindVertexArray(m_vao);
  m_program.Bind();
  glEnable(GL_DEPTH_TEST);
  glUniformMatrix4fv(m_model, 1, GL_FALSE, cube.GetTransform().m);
  glUniformMatrix4fv(m_view, 1, GL_FALSE, view.m);
  glUniformMatrix4fv(m_projection, 1, GL_FALSE, projection.m);
  glDrawArrays(GL_TRIANGLES, 0, 36);
  return true;
}
} // namespace RenderPluginGL
