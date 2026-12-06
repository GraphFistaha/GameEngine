#include "Scene2D.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

struct Scene2D::Submission final : Render::IRenderableScene2D
{
  explicit Submission(Scene2D & scene) noexcept
    : scene(scene)
  {
  }

  ~Submission() override
  {
    if (background)
      scene.m_background = background;
  }

  void SetBackground(const Render::Color3f & color) override { background = color; }
  void AddRect(const Render::Rect2d & rectangle) override
  {
    scene.m_rectangles.push_back(rectangle);
  }

  Scene2D & scene;
  std::optional<Render::Color3f> background;
};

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

void Scene2D::Invalidate() noexcept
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
