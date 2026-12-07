#include "TexturePalette.hpp"

namespace GameFramework::Render
{
bool TexturePalette::TextureData::HasValidPixels() const noexcept
{
  constexpr unsigned BytesPerPixel = 4;
  return width && height && rgba.size() % BytesPerPixel == 0 &&
         std::uint64_t(width) * height == rgba.size() / BytesPerPixel;
}

TexturePalette::~TexturePalette() = default;
} // namespace GameFramework::Render
