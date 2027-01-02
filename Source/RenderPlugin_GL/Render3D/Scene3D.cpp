//=========================================
/// \file Scene3D.cpp
/// \brief Resolves cube materials and groups opaque draws by linked program.
//=========================================
#include "Scene3D.hpp"

#include <cstdint>
#include <filesystem>
#include <memory>

#include <Assets/AssetCache.hpp>
#include <Render/Materials/Material.hpp>
#include <Render/Materials/MaterialCache.hpp>
#include <Render3D/Scene3DSubmission.hpp>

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
  m_cubeGeometryCache.Clear();
  m_drawCallBuffer.Clear();
  m_batches.clear();
}

//--------------------------------------------
//
// Records only cubes with a usable custom or fallback program.
//
//--------------------------------------------
void Scene3D::SubmitCube(const Render::Cube & cube)
{
  const Asset material = cube.GetMaterial();
  if (const CubePipeline * pipeline = ResolvePipeline(material ? &material : nullptr))
  {
    m_cubeGeometryCache.Push(pipeline->GetMaterialGroup(), cube);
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

  GameFramework::MaterialCache * cache =
    GetAssetCacheRegistry().Get<GameFramework::MaterialCache>();
  const std::shared_ptr<GameFramework::Material> data =
    cache ? cache->Load<GameFramework::Material>(material, false /*async*/) : nullptr;
  if (!data)
  {
    return m_defaultPipeline.get();
  }

  const Asset shader = data->GetFragmentShader();
  std::filesystem::path fragment = shader.GetPath();
  fragment.replace_extension(".gl.frag");
  auto [entry, inserted] = m_cubePipelines.try_emplace(fragment);
  if (inserted)
  {
    // A null entry remembers a failed link so later submissions use the fallback immediately.
    const Asset variant(shader.GetType(), shader.GetUUID(), fragment);
    entry->second = CubePipeline::Create(variant);
  }
  return entry->second ? entry->second.get() : m_defaultPipeline.get();
}

//--------------------------------------------
//
// Appends one indirect command for a nonempty group and records its pipeline.
//
//--------------------------------------------
void Scene3D::PrepareBatch(CubePipeline * pipeline)
{
  if (pipeline)
  {
    const DrawCall draw = m_cubeGeometryCache.GetDrawCommand(pipeline->GetMaterialGroup());
    if (!draw.transforms.empty())
    {
      const uint32_t index = m_drawCallBuffer.AddDrawCall(draw.command, draw.transforms);
      if (index != UINT32_MAX)
      {
        m_batches.emplace_back(pipeline, index);
      }
    }
  }
}

//--------------------------------------------
//
// Uploads all groups once and issues one indexed indirect draw per active pipeline.
//
//--------------------------------------------
void Scene3D::Draw()
{
  PrepareBatch(m_defaultPipeline.get());
  for (const auto & [path, pipeline] : m_cubePipelines)
  {
    PrepareBatch(pipeline.get());
  }
  if (m_batches.empty() || !m_drawCallBuffer.Upload())
  {
    return;
  }

  const Mat4f view = m_camera.GetViewMatrix();
  Mat4f projection = m_camera.GetProjectionMatrix();
  if (m_camera.HasZeroToOneDepth())
  {
    // Remap the projection's clip depth to the OpenGL range.
    for (int column = 0; column < 16; column += 4)
    {
      projection.m[column + 2] = 2.0f * projection.m[column + 2] - projection.m[column + 3];
    }
  }

  m_drawCallBuffer.Bind();
  m_cubeGeometryCache.Bind();
  for (const auto & [pipeline, index] : m_batches)
  {
    pipeline->Bind(view, projection);
    const uintptr_t offset = index * sizeof(MultiDrawElementsCommand);
    glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT,
                                reinterpret_cast<const void *>(offset), 1, 0);
  }
}

//--------------------------------------------
//
// Drops all device handles if the owning context is unavailable.
//
//--------------------------------------------
void Scene3D::Abandon() noexcept
{
  m_cubeGeometryCache.Abandon();
  m_drawCallBuffer.Abandon();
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
