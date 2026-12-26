//=========================================
/// \file Scene3DSubmission.cpp
/// \brief Forwards game submissions to the device's persistent 3D scene.
//=========================================
#include "Scene3DSubmission.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

//--------------------------------------------
//
// Borrows the scene for the current frame.
//
//--------------------------------------------
Scene3D::Submission::Submission(Scene3D & scene) noexcept
  : m_scene(&scene)
{
}

//--------------------------------------------
//
// Resolves the cube's pipeline while the device context is current.
//
//--------------------------------------------
void Scene3D::Submission::AddCube(const Render::Cube & cube)
{
  m_scene->SubmitCube(cube);
}

//--------------------------------------------
//
// Copies the camera used for all 3D draws in this frame.
//
//--------------------------------------------
void Scene3D::Submission::SetCamera(const Render::Camera & camera)
{
  m_scene->m_camera = camera;
}
} // namespace RenderPluginGL
