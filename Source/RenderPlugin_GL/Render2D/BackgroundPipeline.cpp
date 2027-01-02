#include "BackgroundPipeline.hpp"

#include <stdexcept>

#include <Shaders/BuiltinShaders.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

BackgroundPipeline::BackgroundPipeline()
{
  InitShaders();
  glGenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for BackgroundPipeline");
}

BackgroundPipeline::~BackgroundPipeline()
{
  if (m_vao)
    glDeleteVertexArrays(1, &m_vao);
}

void BackgroundPipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void BackgroundPipeline::InitShaders()
{
  if (!m_program.AttachShader(BuiltinShaders::Get(BuiltinShaders::BackgroundVertex))
         .AttachShader(BuiltinShaders::Get(BuiltinShaders::BackgroundFragment))
         .Link())
  {
    return;
  }

  m_color = m_program.UniformLocation("uColor");
}

void BackgroundPipeline::Draw(const Render::Color3f & color)
{
  if (!m_program)
    return;

  glBindVertexArray(m_vao);
  m_program.Bind();
  glDisable(GL_DEPTH_TEST);
  glUniform3fv(m_color, 1, color.data());
  glDrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace RenderPluginGL
