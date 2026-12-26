#include "Scene3DSubmission.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

Scene3D::Submission::Submission(Scene3D & scene) noexcept
  : m_scene(&scene)
{
}

void Scene3D::Submission::AddCube(const Render::Cube & cube)
{
  m_scene->m_cubes.push_back(cube);
}

void Scene3D::Submission::SetCamera(const Render::Camera & camera)
{
  m_scene->m_camera = camera;
}
} // namespace RenderPluginGL
