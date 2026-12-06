#include "BackgroundPipeline.hpp"

#include <stdexcept>

namespace RenderPluginGL
{
using namespace GameFramework;

BackgroundPipeline::BackgroundPipeline(const GladGLContext & gl)
  : m_gl(gl)
  , m_program(gl)
  , m_shaders("Background.vert", "Background.frag")
{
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

void BackgroundPipeline::UpdateUniforms() noexcept
{
  m_color = m_program.UniformLocation("uColor");
}

void BackgroundPipeline::Draw(const Render::Color3f & color)
{
  if (m_shaders.AttachChangedShaders(m_program) && m_program.Link())
    UpdateUniforms();
  if (!m_program)
    return;

  m_gl.BindVertexArray(m_vao);
  m_program.Bind();
  m_gl.Disable(GL_DEPTH_TEST);
  m_gl.Uniform3fv(m_color, 1, color.data());
  m_gl.DrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace RenderPluginGL
