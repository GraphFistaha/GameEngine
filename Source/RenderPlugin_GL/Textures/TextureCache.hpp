//=========================================
/// \file    TextureCache.hpp
/// \brief   Per-device resolution of material slots into texture handles.
//=========================================
#pragma once

#include <map>
#include <memory>
#include <optional>

#include <Render/Textures/TextureSlot.hpp>
#include <Textures/TexturePalette.hpp>
#include <Utility/Uuid.hpp>

namespace RenderPluginGL
{
/// Owns a palette and remembers successful and failed resolutions for its lifetime.
class TextureCache final
{
public:
  /// Takes ownership of this device's palette.
  explicit TextureCache(std::unique_ptr<ITexturePalette> palette);

  /// Returns the shader handle after successful upload or nullopt on failure.
  std::optional<TextureHandle> Resolve(const GameFramework::TextureSlot & slot);
  /// Prepares the palette for the current pass and reports success.
  bool Bind();
  /// Discards the device's resources without issuing GL calls.
  void Abandon() noexcept;

private:
  /// Identifies an allocation independently of the material field using it.
  struct TextureKey
  {
    GameFramework::Uuid picture;
    GameFramework::SamplerDesc sampler;

    /// Orders allocations by picture and sampling configuration.
    bool operator<(const TextureKey & other) const noexcept;
  };

  std::unique_ptr<ITexturePalette> m_palette;
  std::map<TextureKey, std::optional<TextureId>> m_entries;
};
} // namespace RenderPluginGL
