//=========================================
/// \file    BindlessTexturePalette.hpp
/// \brief   Collection of resident OpenGL textures.
//=========================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

#include <Textures/Texture.hpp>
#include <Textures/TexturePalette.hpp>

namespace RenderPluginGL
{
/// Retains resident texture-sampler pairs until explicit deletion or device teardown.
class BindlessTexturePalette final : public ITexturePalette
{
public:
  /// Completes outstanding GPU use before the resident textures are destroyed.
  virtual ~BindlessTexturePalette() override;

  /// Reserves a resident texture with undefined pixels, returning nullopt on failure.
  virtual std::optional<TextureId> Create(uint16_t width, uint16_t height,
                                          const GameFramework::SamplerDesc & sampler) override;
  /// Replaces an allocation's pixels while preserving its resident handle.
  virtual bool Upload(TextureId id, GameFramework::PixelFormat format,
                      std::span<const std::byte> pixels) override;
  /// Splits a resident handle into two shader words or returns zero for an invalid ID.
  virtual TextureHandle GetHandle(TextureId id) const noexcept override;
  /// Recycles an allocation whose handle is no longer in use.
  virtual void Delete(TextureId id) override;
  /// Resident textures are accessible without texture-unit bindings.
  virtual bool Bind() override;
  /// Abandons every texture after loss of the device context.
  virtual void Abandon() noexcept override;

private:
  /// Checks that the ID refers to a live allocation.
  bool IsValid(TextureId id) const noexcept;

  // Keep the reserved zero slot empty.
  std::vector<std::optional<Texture>> m_textures = std::vector<std::optional<Texture>>(1);
  std::vector<TextureId> m_freeIndices;
};
} // namespace RenderPluginGL
