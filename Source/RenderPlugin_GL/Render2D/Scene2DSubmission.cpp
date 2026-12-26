#include "Scene2DSubmission.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

Scene2D::Submission::Submission(Scene2D & scene) noexcept
  : m_scene(&scene)
{
}

Scene2D::Submission::~Submission()
{
  if (m_background)
  {
    m_scene->m_background = m_background;
  }
}

void Scene2D::Submission::SetBackground(const Render::Color3f & color)
{
  m_background = color;
}

void Scene2D::Submission::AddRect(const Render::Rect2d & rectangle)
{
  m_scene->m_rectangles.push_back(rectangle);
}
} // namespace RenderPluginGL
