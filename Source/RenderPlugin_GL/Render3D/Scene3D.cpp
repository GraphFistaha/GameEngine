//=========================================
/// \file Scene3D.cpp
/// \brief Resolves cube materials and groups opaque draws by linked program.
//=========================================
#include "Scene3D.hpp"

#include <algorithm>
#include <functional>

#include <Assets/AssetCache.hpp>
#include <Materials/Material.hpp>
#include <Materials/MaterialCache.hpp>

#include "Scene3DSubmission.hpp"

namespace RenderPluginGL
{
using namespace GameFramework;

//--------------------------------------------
//
// Opens a submission handle for this device's current frame.
//
//--------------------------------------------
Render::Scene3DUPtr Scene3D::Acquire()
{
  return std::make_unique<Submission>(*this);
}

//--------------------------------------------
//
// Clears the previous frame while keeping device resources and command storage.
//
//--------------------------------------------
void Scene3D::BeginFrame() noexcept
{
  m_camera = {};
  m_drawCommands.clear();
}

//--------------------------------------------
//
// Records only cubes with a usable custom or fallback program.
//
//--------------------------------------------
void Scene3D::SubmitCube(const Render::Cube & cube)
{
  if (CubePipeline * pipeline = ResolvePipeline(cube.GetMaterial()))
  {
    m_drawCommands.push_back({pipeline, cube.GetTransform()});
  }
}

//--------------------------------------------
//
// Shares a device pipeline across materials that select the same GL shader.
//
//--------------------------------------------
CubePipeline * Scene3D::ResolvePipeline(const Asset * material)
{
  if (!material)
  {
    return m_defaultPipeline.get();
  }

  Assets::MaterialCache * cache = GetAssetCacheRegistry().Get<Assets::MaterialCache>();
  const std::shared_ptr<Assets::Material> data =
    cache ? cache->Load<Assets::Material>(material, false /*async*/) : nullptr;
  if (!data)
  {
    return m_defaultPipeline.get();
  }

  std::filesystem::path fragment = data->GetFragmentShader();
  fragment.replace_extension(".gl.frag");
  auto [entry, inserted] = m_cubePipelines.try_emplace(fragment);
  if (inserted)
  {
    // A null entry remembers a failed link so later submissions use the fallback immediately.
    entry->second = CubePipeline::Create(fragment);
  }
  return entry->second ? entry->second.get() : m_defaultPipeline.get();
}

//--------------------------------------------
//
// Sorts the current frame so every active pipeline binds once.
//
//--------------------------------------------
void Scene3D::Draw()
{
  const Mat4f view = m_camera.GetViewMatrix();
  Mat4f projection = m_camera.GetProjectionMatrix();
  if (m_camera.HasZeroToOneDepth())
  {
    // Remap the projection's clip depth to the OpenGL 3.3 range.
    for (int column = 0; column < 16; column += 4)
    {
      projection.m[column + 2] = 2.0f * projection.m[column + 2] - projection.m[column + 3];
    }
  }

  std::ranges::sort(m_drawCommands, std::less<>{}, &CubeDrawCommand::pipeline);
  CubePipeline * currentPipeline = nullptr;
  for (const CubeDrawCommand & command : m_drawCommands)
  {
    if (command.pipeline != currentPipeline)
    {
      currentPipeline = command.pipeline;
      currentPipeline->Bind(view, projection);
    }
    currentPipeline->Draw(command.transform);
  }
}

//--------------------------------------------
//
// Drops handles for every linked program if the owning context is unavailable.
//
//--------------------------------------------
void Scene3D::Abandon() noexcept
{
  if (m_defaultPipeline)
  {
    m_defaultPipeline->Abandon();
  }
  for (const auto & [path, pipeline] : m_cubePipelines)
  {
    if (pipeline)
    {
      pipeline->Abandon();
    }
  }
}
} // namespace RenderPluginGL
