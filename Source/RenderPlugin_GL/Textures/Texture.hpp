//=========================================
/// \file    Texture.hpp
/// \brief   Exclusive ownership of one resident texture and sampler.
//=========================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include <OpenGL.h>
#include <Render/Textures/PixelFormat.hpp>
#include <Render/Textures/SamplerDesc.hpp>

namespace RenderPluginGL
{
/// Owns a resident texture-sampler pair on one current GL context.
/// Finish outstanding GPU uses before releasing or replacing the owner.
class Texture final
{
public:
  /// Allocates empty storage and establishes residency, returning nullopt on failure.
  static std::optional<Texture> Create(uint16_t width, uint16_t height,
                                       const GameFramework::SamplerDesc & sampler);
  /// Releases residency and both objects on the owning context unless abandoned.
  ~Texture();

  /// Texture ownership is exclusive.
  Texture(const Texture &) = delete;
  /// Texture ownership cannot be copied.
  Texture & operator=(const Texture &) = delete;
  /// Transfers ownership, leaving the source empty.
  Texture(Texture && other) noexcept;
  /// Releases the current allocation and takes ownership from the source.
  Texture & operator=(Texture && other) noexcept;

  /// Replaces all pixels synchronously, returning false on invalid input or transfer failure.
  bool Upload(GameFramework::PixelFormat format, std::span<const std::byte> pixels);
  /// Returns the resident handle. Sample only after the first successful upload.
  GLuint64 GetHandle() const noexcept;
  /// Returns the allocation width in pixels.
  uint16_t Width() const noexcept;
  /// Returns the allocation height in pixels.
  uint16_t Height() const noexcept;
  /// Discards ownership without driver calls after context loss.
  void Abandon() noexcept;

private:
  /// Creates an empty owner for acquisition in Create.
  Texture() = default;
  /// Checks the driver error flag at texture operation boundaries.
  static bool CheckErrors() noexcept;
  /// Releases any objects acquired so far and resets the owner.
  void Release() noexcept;

  GLuint m_texture = 0;
  GLuint m_sampler = 0;
  GLuint64 m_handle = 0;
  uint16_t m_width = 0;
  uint16_t m_height = 0;
};
} // namespace RenderPluginGL
