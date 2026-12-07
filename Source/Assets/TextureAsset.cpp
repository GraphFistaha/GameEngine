#include "TextureAsset.hpp"

#include <limits>

#include <Files/FileManager.hpp>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#include <stb_image.h>

namespace Assets
{
TextureAsset::TextureAsset(unsigned width, unsigned height, PixelBuffer pixels) noexcept
  : m_width(width)
  , m_height(height)
  , m_pixels(std::move(pixels))
{
}

bool TextureAsset::IsReadyToUse() const noexcept
{
  return static_cast<bool>(m_pixels);
}

unsigned TextureAsset::Width() const noexcept
{
  return m_width;
}

unsigned TextureAsset::Height() const noexcept
{
  return m_height;
}

std::span<const unsigned char> TextureAsset::Pixels() const noexcept
{
  return {m_pixels.get(), static_cast<size_t>(m_width) * m_height * 4};
}

std::shared_ptr<TextureAsset> TextureAsset::Read(const std::filesystem::path & path)
{
  return Decode(ReadEncoded(path));
}

std::vector<unsigned char> TextureAsset::ReadEncoded(const std::filesystem::path & path)
{
  if (path.empty())
    return {};
  const auto file = GameFramework::GetFileManager().OpenReadBinary(path);
  if (!file)
    return {};
  const auto size = file->Size();
  if (size == 0 || size > std::numeric_limits<int>::max())
    return {};

  std::vector<unsigned char> encoded(size);
  const auto bytes = std::as_writable_bytes(std::span(encoded));
  for (size_t offset = 0; offset < size;)
  {
    const auto count = file->Read(bytes.subspan(offset));
    if (count == 0)
      return {};
    offset += count;
  }

  return encoded;
}

std::shared_ptr<TextureAsset> TextureAsset::Decode(std::span<const unsigned char> encoded)
{
  if (encoded.empty())
    return {};
  int width = 0;
  int height = 0;
  PixelBuffer pixels(stbi_load_from_memory(encoded.data(), static_cast<int>(encoded.size()), &width,
                                           &height, nullptr, STBI_rgb_alpha),
                     stbi_image_free);
  if (!pixels)
    return {};

  return std::shared_ptr<TextureAsset>(new TextureAsset(width, height, std::move(pixels)));
}
} // namespace Assets
