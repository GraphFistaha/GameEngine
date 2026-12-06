#include "BackgroundPipeline.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

BackgroundPipeline::BackgroundPipeline(const GladGLContext & gl)
  : m_resources(gl, "Background.vert", "Background.frag")
{
}

void BackgroundPipeline::UpdateUniforms(const Program & program) noexcept
{
  m_color = program.UniformLocation("uColor");
}

void BackgroundPipeline::Draw(const Render::Color3f & color)
{
  const auto result = m_resources.Bind();
  if (result == PipelineResources::BindResult::Unavailable)
    return;
  if (result == PipelineResources::BindResult::Relinked)
    UpdateUniforms(m_resources.GetProgram());

  const auto & gl = m_resources.GL();
  gl.Disable(GL_DEPTH_TEST);
  gl.Uniform3fv(m_color, 1, color.data());
  gl.DrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace RenderPluginGL
