//=========================================
/// \file    TexturePalette.hpp
/// \brief   Context-bound texture storage and shader access.
//=========================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

#include <Render/Textures/PixelFormat.hpp>
#include <Render/Textures/SamplerDesc.hpp>
#include <Textures/TextureId.hpp>

namespace RenderPluginGL
{
/// Manages a device's texture allocations. Use on the owning current context.
class ITexturePalette
{
public:
  /// Releases all allocations unless the context has been abandoned.
  virtual ~ITexturePalette() = default;

  /// Reserves empty storage, returning nullopt if allocation failed.
  virtual std::optional<TextureId> Create(uint16_t width, uint16_t height,
                                          const GameFramework::SamplerDesc & sampler) = 0;
  /// Copies the complete image synchronously and reports transfer success.
  virtual bool Upload(TextureId id, GameFramework::PixelFormat format,
                      std::span<const std::byte> pixels) = 0;
  /// Returns the shader representation or zero for an invalid ID. Upload before sampling.
  virtual TextureHandle GetHandle(TextureId id) const noexcept = 0;
  /// Releases an allocation after all submitted GPU uses have completed.
  virtual void Delete(TextureId id) = 0;
  /// Prepares the palette for drawing and reports success.
  virtual bool Bind() = 0;
  /// Discards resources without invoking a lost context.
  virtual void Abandon() noexcept = 0;
};
} // namespace RenderPluginGL
