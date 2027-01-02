//=========================================
/// \file CubePipeline.cpp
/// \brief Links the cube vertex stage with one material and binds shared state.
//=========================================
#include "CubePipeline.hpp"

#include <utility>

#include <Render3D/CubeGeometryCache/CubeGeometryCache.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

//--------------------------------------------
//
// Links the shader pair before allocating a pipeline for the current context.
//
//--------------------------------------------
std::unique_ptr<CubePipeline> CubePipeline::Create(const Asset & fragmentShader)
{
  auto program = std::make_unique<Program>();
  program->AttachShader(CubeGeometryCache::GetVertexShader());
  if (OpenGL::GetActiveOpenGL()->SupportsBindlessTextures())
  {
    program->AttachShader(fragmentShader, {"BINDLESS_TEXTURES"});
  }
  else
  {
    program->AttachShader(fragmentShader);
  }
  if (!program->Link())
  {
    return {};
  }

  return std::unique_ptr<CubePipeline>(new CubePipeline(std::move(program)));
}

//--------------------------------------------
//
// Assigns one stable group to the linked material and caches its camera uniforms.
//
//--------------------------------------------
CubePipeline::CubePipeline(std::unique_ptr<Program> linkedProgram)
  : m_groups{{MaterialData{}, AcquireMaterialGroup()}}
  , m_program(std::move(linkedProgram))
  , m_view(m_program->UniformLocation("uView"))
  , m_projection(m_program->UniformLocation("uProjection"))
{
}

//--------------------------------------------
//
// Releases the linked program through its owner.
//
//--------------------------------------------
CubePipeline::~CubePipeline() = default;

//--------------------------------------------
//
// A draw must sample the same handles across all instances on ARB_bindless_texture.
//
//--------------------------------------------
MaterialGroup CubePipeline::ResolveGroup(const MaterialData & material)
{
  auto [entry, inserted] = m_groups.try_emplace(material);
  if (inserted)
  {
    entry->second = AcquireMaterialGroup();
  }
  return entry->second;
}

//--------------------------------------------
//
// Borrow the group keys until the pipeline is released.
//
//--------------------------------------------
const std::map<MaterialData, MaterialGroup> & CubePipeline::GetGroups() const noexcept
{
  return m_groups;
}

//--------------------------------------------
//
// The zero-handle pair sorts first and exists for the pipeline lifetime.
//
//--------------------------------------------
MaterialGroup CubePipeline::GetMaterialGroup() const noexcept
{
  return m_groups.begin()->second;
}

//--------------------------------------------
//
// Drops handles that cannot be deleted after context loss.
//
//--------------------------------------------
void CubePipeline::Abandon() noexcept
{
  m_program->Abandon();
}

//--------------------------------------------
//
// Applies shared state once for all cubes using this program.
//
//--------------------------------------------
void CubePipeline::Bind(const Mat4f & view, const Mat4f & projection)
{
  m_program->Bind();
  glEnable(GL_DEPTH_TEST);
  glUniformMatrix4fv(m_view, 1, GL_FALSE, view.m);
  glUniformMatrix4fv(m_projection, 1, GL_FALSE, projection.m);
}
} // namespace RenderPluginGL
