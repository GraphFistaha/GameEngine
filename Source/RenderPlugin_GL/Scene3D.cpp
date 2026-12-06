#include "Scene3D.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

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
