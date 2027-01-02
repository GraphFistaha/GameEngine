//=========================================
/// \file    Cube.hpp
/// \brief   Declares the cube render primitive.
//=========================================
#pragma once
#include <Assets/AssetSlot.hpp>
#include <Game/Math.hpp>
#include <Render/RenderPrimitive.hpp>
#include <Utility/Uuid.hpp>

namespace GameFramework::Render
{
/// Describes a cube and its surface material.
struct GAME_FRAMEWORK_API Cube : public IRenderPrimitive
{
  /// Creates a cube with no material.
  Cube();
  /// Places a cube and selects its material by UUID.
  explicit Cube(const Vec3f & pos, Uuid material);

public:
  /// Returns the model transform.
  const Mat4f & GetTransform() const & noexcept;
  /// Returns a material snapshot or an empty asset for the default surface.
  Asset GetMaterial() const;

public: // IHashable
  /// Hashes the model transform.
  size_t Hash() const noexcept;

private:
  Mat4f m_transform;
  AssetSlot m_material{AssetTypes::Material};
};

static_assert(Hashable<Cube>);

} // namespace GameFramework::Render
