//=========================================
/// \file Scene3D.cpp
/// \brief Resolves cube materials and groups opaque draws by linked program.
//=========================================
#include "Scene3D.hpp"

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <optional>

#include <Assets/AssetCache.hpp>
#include <Render/Materials/Material.hpp>
#include <Render/Materials/MaterialCache.hpp>
#include <Render3D/Scene3DSubmission.hpp>
#include <Textures/BindlessTexturePalette.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

//--------------------------------------------
//
// Only texture-backed materials require the optional bindless extension.
//
//--------------------------------------------
Scene3D::Scene3D()
  : m_textureCache(OpenGL::GetActiveOpenGL()->SupportsBindlessTextures()
                     ? std::make_unique<BindlessTexturePalette>()
                     : nullptr)
{
  if (!OpenGL::GetActiveOpenGL()->SupportsBindlessTextures())
  {
    std::fputs("OpenGL bindless textures unavailable. Textured materials will use fallback.\n",
               stderr);
  }
}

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
  MaterialData resolved{};
  if (CubePipeline * pipeline = ResolvePipeline(material ? &material : nullptr, resolved))
  {
    m_cubeGeometryCache.Push(pipeline->ResolveGroup(resolved), cube);
  }
}

//--------------------------------------------
//
// Shares a device pipeline across materials that select the same GL shader.
//
//--------------------------------------------
CubePipeline * Scene3D::ResolvePipeline(const Asset * material, MaterialData & resolved)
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

  MaterialData handles{};
  for (const TextureSlot & slot : data->GetTextures())
  {
    const std::optional<TextureHandle> handle = m_textureCache.Resolve(slot);
    if (!handle)
    {
      return m_defaultPipeline.get();
    }
    switch (slot.semantic)
    {
      case TextureSemantic::Diffuse:
        handles.diffuseTexture = *handle;
        break;
      case TextureSemantic::Normal:
        handles.normalTexture = *handle;
        break;
    }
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
  if (!entry->second)
  {
    return m_defaultPipeline.get();
  }
  resolved = handles;
  return entry->second.get();
}

//--------------------------------------------
//
// Keep all material commands for one pipeline contiguous for a single multi-draw.
//
//--------------------------------------------
void Scene3D::PrepareBatch(CubePipeline * pipeline)
{
  if (!pipeline)
  {
    return;
  }
  uint32_t first = 0;
  GLsizei count = 0;
  for (const auto & [material, group] : pipeline->GetGroups())
  {
    const DrawCall draw = m_cubeGeometryCache.GetDrawCommand(group);
    if (draw.transforms.empty())
    {
      continue;
    }
    const uint32_t index = m_drawCallBuffer.AddDrawCall(draw.command, draw.transforms, material);
    if (index != UINT32_MAX)
    {
      if (!count)
      {
        first = index;
      }
      ++count;
    }
  }
  if (count)
  {
    m_batches.emplace_back(pipeline, first, count);
  }
}

//--------------------------------------------
//
// Uploads all groups once and issues one multi-draw per active pipeline.
//
//--------------------------------------------
void Scene3D::Draw()
{
  PrepareBatch(m_defaultPipeline.get());
  for (const auto & [path, pipeline] : m_cubePipelines)
  {
    PrepareBatch(pipeline.get());
  }
  if (m_batches.empty() || !m_drawCallBuffer.Upload() || !m_textureCache.Bind())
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
  for (const auto & [pipeline, index, count] : m_batches)
  {
    pipeline->Bind(view, projection);
    const uintptr_t offset = index * sizeof(MultiDrawElementsCommand);
    glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT,
                                reinterpret_cast<const void *>(offset), count, 0);
  }
}

//--------------------------------------------
//
// Drops all device handles if the owning context is unavailable.
//
//--------------------------------------------
void Scene3D::Abandon() noexcept
{
  m_textureCache.Abandon();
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
