#include "Scene.hpp"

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

struct Scene3D::Submission final : Render::IRenderableScene3D
{
  explicit Submission(Scene3D & scene) noexcept
    : scene(scene)
  {
  }

  void AddCube(const Render::Cube & cube) override { scene.m_cubes.push_back(cube); }
  void SetCamera(const Render::Camera & camera) override { scene.m_camera = camera; }

  Scene3D & scene;
};

Scene3D::Scene3D(const GladGLContext & gl)
  : m_gl(gl)
  , m_defaultPipeline(gl)
{
}

Render::Scene3DUPtr Scene3D::Acquire()
{
  return std::make_unique<Submission>(*this);
}

void Scene3D::BeginFrame() noexcept
{
  m_camera = {};
  m_cubes.clear();
}

void Scene3D::Draw()
{
  const auto view = m_camera.GetViewMatrix();
  auto projection = m_camera.GetProjectionMatrix();
  if (m_camera.HasZeroToOneDepth())
  {
    // Remap the projection's clip depth to the OpenGL 3.3 range.
    for (int column = 0; column < 16; column += 4)
      projection.m[column + 2] = 2.0f * projection.m[column + 2] - projection.m[column + 3];
  }

  for (const auto & cube : m_cubes)
  {
    if (const auto * material = cube.GetMaterial())
    {
      const auto & path = material->GetPath();
      auto pipeline = m_materialPipelines.try_emplace(path, m_gl, path).first;
      if (pipeline->second.Draw(cube, view, projection))
        continue;
    }
    m_defaultPipeline.Draw(cube, view, projection);
  }
}

void Scene3D::Invalidate() noexcept
{
  m_defaultPipeline.Invalidate();
  for (auto & [path, pipeline] : m_materialPipelines)
    pipeline.Invalidate();
}

void Scene3D::Abandon() noexcept
{
  m_defaultPipeline.Abandon();
  for (auto & [path, pipeline] : m_materialPipelines)
    pipeline.Abandon();
}
} // namespace RenderPluginGL
