#pragma once
#include <Game/Math.hpp>
#include <Render/RenderPrimitive.hpp>

namespace GameFramework::Render
{

struct PerspectiveSettings final
{
  float fov = 45.0f;           ///< field of view in degrees
  float aspectRatio = 1.0f;    ///< height / width
  Vec2f zRange{0.01f, 100.0f}; ///< how long you can view
};

struct OrthogonalSettings final
{
  Vec2f xRange{-100.0f, 100.0f};
  Vec2f yRange{-100.0f, 100.0f};
  Vec2f zRange{-100.0f, 100.0f};
};


class GAME_FRAMEWORK_API Camera final : public IRenderPrimitive
{
public:
  Camera() = default;

  void SetPlacement(const Vec3f & pos, const Vec3f & direction,
                    const Vec3f & Up = {0.0f, 1.0f, 0.0f});
  void SetPerspectiveSettings(const PerspectiveSettings & settings);
  void SetOrthogonalSettings(const OrthogonalSettings & settings);

  Mat4f GetViewMatrix() const noexcept;
  Mat4f GetProjectionMatrix() const noexcept;
  /// @brief Reports whether the projection maps depth to zero through one.
  bool HasZeroToOneDepth() const noexcept { return m_zeroToOneDepth; }
  Mat4f GetVP() const noexcept;
  //Vec3f GetRightVector() const noexcept;
  //Vec3f GetFrontVector() const noexcept;

public: // IHashable
  size_t Hash() const noexcept;

private:
  bool m_zeroToOneDepth = false;
  Mat4f m_projMatrix;
  Mat4f m_viewMatrix;
};

// concepts
static_assert(Hashable<Camera>);

} // namespace GameFramework::Render
