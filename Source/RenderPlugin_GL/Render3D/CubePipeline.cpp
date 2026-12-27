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
std::unique_ptr<CubePipeline> CubePipeline::Create(const std::filesystem::path & fragmentShader)
{
  auto program = std::make_unique<Program>();
  if (!program->AttachShader(CubeGeometryCache::GetVertexShaderPath())
         .AttachShader(fragmentShader)
         .Link())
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
  : m_materialGroup(AcquireMaterialGroup())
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
// Identifies all instances submitted for this material.
//
//--------------------------------------------
MaterialGroup CubePipeline::GetMaterialGroup() const noexcept
{
  return m_materialGroup;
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
