#include "Rect2DPipeline.hpp"

#include <stdexcept>

namespace RenderPluginGL
{
using namespace GameFramework;

Rect2DPipeline::Rect2DPipeline(const GladGLContext & gl)
  : m_gl(gl)
  , m_program(gl)
{
  InitShaders();
  m_gl.GenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for Rect2DPipeline");
}

Rect2DPipeline::~Rect2DPipeline()
{
  if (m_vao)
    m_gl.DeleteVertexArrays(1, &m_vao);
}

void Rect2DPipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void Rect2DPipeline::Invalidate()
{
  InitShaders();
}

void Rect2DPipeline::InitShaders()
{
  m_program.AttachShader(GL_VERTEX_SHADER, "RenderPluginGLData/Shaders/Rectangle.vert");
  m_program.AttachShader(GL_FRAGMENT_SHADER, "RenderPluginGLData/Shaders/Fallback.frag");
  if (!m_program.Link())
    return;

  m_rect = m_program.UniformLocation("uRect");
}

void Rect2DPipeline::Draw(std::span<const Render::Rect2d> rectangles)
{
  if (rectangles.empty())
    return;

  if (!m_program)
    return;

  m_gl.BindVertexArray(m_vao);
  m_program.Bind();
  m_gl.Disable(GL_DEPTH_TEST);
  for (const auto & rect : rectangles)
  {
    m_gl.Uniform4f(m_rect, rect.X(), rect.Y(), rect.Width(), rect.Height());
    m_gl.DrawArrays(GL_TRIANGLES, 0, 6);
  }
}
} // namespace RenderPluginGL
