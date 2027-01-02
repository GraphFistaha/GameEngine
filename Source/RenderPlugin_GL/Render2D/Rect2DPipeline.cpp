#include "Rect2DPipeline.hpp"

#include <stdexcept>

#include <Shaders/BuiltinShaders.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

Rect2DPipeline::Rect2DPipeline()
{
  InitShaders();
  glGenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for Rect2DPipeline");
}

Rect2DPipeline::~Rect2DPipeline()
{
  if (m_vao)
    glDeleteVertexArrays(1, &m_vao);
}

void Rect2DPipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void Rect2DPipeline::InitShaders()
{
  if (!m_program.AttachShader(BuiltinShaders::Get(BuiltinShaders::RectangleVertex))
         .AttachShader(BuiltinShaders::Get(BuiltinShaders::FallbackFragment))
         .Link())
  {
    return;
  }

  m_rect = m_program.UniformLocation("uRect");
}

void Rect2DPipeline::Draw(std::span<const Render::Rect2d> rectangles)
{
  if (rectangles.empty())
    return;

  if (!m_program)
    return;

  glBindVertexArray(m_vao);
  m_program.Bind();
  glDisable(GL_DEPTH_TEST);
  for (const auto & rect : rectangles)
  {
    glUniform4f(m_rect, rect.X(), rect.Y(), rect.Width(), rect.Height());
    glDrawArrays(GL_TRIANGLES, 0, 6);
  }
}
} // namespace RenderPluginGL
