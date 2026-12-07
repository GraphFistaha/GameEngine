#include "Scene2D.hpp"

#include <RenderPlugin_GL/Render2D/Scene2DSubmission.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

Scene2D::Scene2D(const GladGLContext & gl)
  : m_backgroundPipeline(gl)
  , m_rectanglePipeline(gl)
{
}

Render::Scene2DUPtr Scene2D::Acquire()
{
  return std::make_unique<Submission>(*this);
}

void Scene2D::BeginFrame() noexcept
{
  m_background.reset();
  m_rectangles.clear();
}

void Scene2D::Draw()
{
  if (m_background)
    m_backgroundPipeline.Draw(*m_background);
  m_rectanglePipeline.Draw(m_rectangles);
}

void Scene2D::Invalidate()
{
  m_backgroundPipeline.Invalidate();
  m_rectanglePipeline.Invalidate();
}

void Scene2D::Abandon() noexcept
{
  m_backgroundPipeline.Abandon();
  m_rectanglePipeline.Abandon();
}
} // namespace RenderPluginGL
