#include "Scene3D.hpp"

#include <cstdlib>
#include <string_view>

#include <RenderPlugin_GL/Render3D/Scene3DSubmission.hpp>
#include <RenderPlugin_GL/Textures/ArrayTexturePalette.hpp>
#include <RenderPlugin_GL/Textures/BindlessTexturePalette.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

Scene3D::Scene3D(const GladGLContext & gl)
  : m_gl(gl)
  , m_defaultPipeline(gl)
{
  const auto * mode = std::getenv("GAMEENGINE_GL_TEXTURE_PALETTE");
  const bool forceArray = mode && std::string_view(mode) == "array";
  m_bindless = !forceArray && BindlessTexturePalette::IsSupported(gl);
  if (m_bindless)
    m_texturePalette = std::make_unique<BindlessTexturePalette>(gl, m_contextAlive);
  else
    m_texturePalette = std::make_unique<ArrayTexturePalette>(gl, m_contextAlive);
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
      auto pipeline =
        m_materialPipelines.try_emplace(path, m_gl, path, m_texturePalette.get(), m_bindless).first;
      if (pipeline->second.Draw(cube, view, projection))
        continue;
    }
    m_defaultPipeline.Draw(cube, view, projection);
  }
}

void Scene3D::Invalidate()
{
  m_defaultPipeline.Invalidate();
  for (auto & [path, pipeline] : m_materialPipelines)
    pipeline.Invalidate();
}

void Scene3D::Abandon() noexcept
{
  m_contextAlive = false;
  m_defaultPipeline.Abandon();
  for (auto & [path, pipeline] : m_materialPipelines)
    pipeline.Abandon();
}
} // namespace RenderPluginGL
