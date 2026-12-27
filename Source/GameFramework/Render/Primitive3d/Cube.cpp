//=========================================
/// \file    Cube.cpp
/// \brief   Implements cube placement and material selection.
//=========================================
#define USE_GLM
#define GLM_ENABLE_EXPERIMENTAL
#include "Cube.hpp"

#include <glm/gtx/hash.hpp>
#include <Utility/Utility.hpp>

namespace GameFramework::Render
{

//--------------------------------------------
//
// Creates a cube with no material.
//
//--------------------------------------------
Cube::Cube()
{
}

//--------------------------------------------
//
// Places a cube and selects its material by UUID.
//
//--------------------------------------------
Cube::Cube(const Vec3f & pos, Uuid material)
{
  glm::mat4 m = glm::identity<glm::mat4>();
  m = glm::translate(m, CastToGLM(pos));
  m_transform = CastFromGLM(m);
  m_material.SetAsset(material);
}

//--------------------------------------------
//
// Returns the model transform.
//
//--------------------------------------------
const Mat4f & Cube::GetTransform() const & noexcept
{
  return m_transform;
}

//--------------------------------------------
//
// Returns a material snapshot or an empty asset for the default surface.
//
//--------------------------------------------
Asset Cube::GetMaterial() const
{
  return m_material.GetAsset();
}

//--------------------------------------------
//
// Hashes the model transform.
//
//--------------------------------------------
size_t Cube::Hash() const noexcept
{
  size_t seed = 0;
  Utils::combined_hash(seed, CastToGLM(m_transform));
  return seed;
}

} // namespace GameFramework::Render
