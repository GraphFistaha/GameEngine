#include "CubePipeline.hpp"

#include <stdexcept>
#include <utility>

namespace RenderPluginGL
{
using namespace GameFramework;

CubePipeline::CubePipeline(const GladGLContext & gl, std::filesystem::path material)
  : m_gl(gl)
  , m_program(gl)
  , m_shaders("Cube.vert", "Fallback.frag", std::move(material))
{
  m_gl.GenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for CubePipeline");
}

CubePipeline::~CubePipeline()
{
  if (m_vao)
    m_gl.DeleteVertexArrays(1, &m_vao);
}

void CubePipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void CubePipeline::UpdateUniforms() noexcept
{
  m_model = m_program.UniformLocation("uModel");
  m_view = m_program.UniformLocation("uView");
  m_projection = m_program.UniformLocation("uProjection");
}

bool CubePipeline::Draw(const Render::Cube & cube, const Mat4f & view, const Mat4f & projection)
{
  if (m_shaders.AttachChangedShaders(m_program) && m_program.Link())
    UpdateUniforms();
  if (!m_program)
    return false;

  m_gl.BindVertexArray(m_vao);
  m_program.Bind();
  m_gl.Enable(GL_DEPTH_TEST);
  m_gl.UniformMatrix4fv(m_model, 1, GL_FALSE, cube.GetTransform().m);
  m_gl.UniformMatrix4fv(m_view, 1, GL_FALSE, view.m);
  m_gl.UniformMatrix4fv(m_projection, 1, GL_FALSE, projection.m);
  m_gl.DrawArrays(GL_TRIANGLES, 0, 36);
  return true;
}
} // namespace RenderPluginGL
