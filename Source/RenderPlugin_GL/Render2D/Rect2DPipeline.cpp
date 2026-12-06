#include "Rect2DPipeline.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

Rect2DPipeline::Rect2DPipeline(const GladGLContext & gl)
  : m_resources(gl, "Rectangle.vert", "Fallback.frag")
{
}

void Rect2DPipeline::UpdateUniforms(const Program & program) noexcept
{
  m_rect = program.UniformLocation("uRect");
}

void Rect2DPipeline::Draw(std::span<const Render::Rect2d> rectangles)
{
  if (rectangles.empty())
    return;

  const auto result = m_resources.Bind();
  if (result == PipelineResources::BindResult::Unavailable)
    return;
  if (result == PipelineResources::BindResult::Relinked)
    UpdateUniforms(m_resources.GetProgram());

  const auto & gl = m_resources.GL();
  gl.Disable(GL_DEPTH_TEST);
  for (const auto & rect : rectangles)
  {
    gl.Uniform4f(m_rect, rect.X(), rect.Y(), rect.Width(), rect.Height());
    gl.DrawArrays(GL_TRIANGLES, 0, 6);
  }
}
} // namespace RenderPluginGL
