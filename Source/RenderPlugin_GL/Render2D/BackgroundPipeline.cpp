#include "BackgroundPipeline.hpp"

#include <stdexcept>

namespace RenderPluginGL
{
using namespace GameFramework;

BackgroundPipeline::BackgroundPipeline(const GladGLContext & gl)
  : m_gl(gl)
  , m_program(gl)
{
  InitShaders();
  m_gl.GenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for BackgroundPipeline");
}

BackgroundPipeline::~BackgroundPipeline()
{
  if (m_vao)
    m_gl.DeleteVertexArrays(1, &m_vao);
}

void BackgroundPipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void BackgroundPipeline::Invalidate()
{
  InitShaders();
}

void BackgroundPipeline::InitShaders()
{
  m_program.AttachShader(GL_VERTEX_SHADER, "RenderPluginGLData/Shaders/Background.vert");
  m_program.AttachShader(GL_FRAGMENT_SHADER, "RenderPluginGLData/Shaders/Background.frag");
  if (!m_program.Link())
    return;

  m_color = m_program.UniformLocation("uColor");
}

void BackgroundPipeline::Draw(const Render::Color3f & color)
{
  if (!m_program)
    return;

  m_gl.BindVertexArray(m_vao);
  m_program.Bind();
  m_gl.Disable(GL_DEPTH_TEST);
  m_gl.Uniform3fv(m_color, 1, color.data());
  m_gl.DrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace RenderPluginGL
