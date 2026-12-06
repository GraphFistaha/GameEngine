#include "CubePipeline.hpp"

#include <utility>

namespace RenderPluginGL
{
using namespace GameFramework;

CubePipeline::CubePipeline(const GladGLContext & gl, std::filesystem::path material)
  : m_resources(gl, "Cube.vert", "Fallback.frag", std::move(material))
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
  const auto result = m_resources.Bind();
  if (result == PipelineResources::BindResult::Unavailable)
    return false;
  if (result == PipelineResources::BindResult::Relinked)
    UpdateUniforms(m_resources.GetProgram());

  const auto & gl = m_resources.GL();
  gl.Enable(GL_DEPTH_TEST);
  gl.UniformMatrix4fv(m_model, 1, GL_FALSE, cube.GetTransform().m);
  gl.UniformMatrix4fv(m_view, 1, GL_FALSE, view.m);
  gl.UniformMatrix4fv(m_projection, 1, GL_FALSE, projection.m);
  gl.DrawArrays(GL_TRIANGLES, 0, 36);
  return true;
}
} // namespace RenderPluginGL
