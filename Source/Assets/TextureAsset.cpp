//=========================================
/// \file TextureAsset.cpp
/// \brief Loads and decodes texture data from the virtual file system.
/// \author GraphFistaha
//=========================================
#include "TextureAsset.hpp"

#include <limits>
#include <utility>
#include <vector>

#include <Assets/AssetCache.hpp>
#include <Files/FileManager.hpp>
#include <stb_image.h>

namespace Assets
{
static_assert(GameFramework::ReadableAsset<TextureAsset>);

namespace
{
/// @brief Reads the encoded image on the virtual file-system thread.
std::vector<std::uint8_t> ReadFile(const std::filesystem::path & path)
{
  if (path.empty())
    return {};
  const auto file = GameFramework::GetFileManager().OpenReadBinary(path);
  if (!file)
    return {};
  const auto size = file->Size();
  if (size == 0 || size > std::numeric_limits<int>::max())
    return {};

  std::vector<std::uint8_t> encoded(size);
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
} // namespace

TextureAsset::TextureAsset(std::uint32_t width, std::uint32_t height, PixelBuffer pixels) noexcept
  : m_width(width)
  , m_height(height)
  , m_pixels(std::move(pixels))
{
}

bool TextureAsset::IsReadyToUse() const noexcept
{
  return static_cast<bool>(m_pixels);
}

std::uint32_t TextureAsset::Width() const noexcept
{
  return m_width;
}

std::uint32_t TextureAsset::Height() const noexcept
{
  return m_height;
}

std::span<const std::uint8_t> TextureAsset::Pixels() const noexcept
{
  if (!m_pixels)
    return {};
  return {m_pixels.get(), static_cast<size_t>(m_width) * m_height * 4};
}

std::shared_ptr<TextureAsset> TextureAsset::Read(const std::filesystem::path & path)
{
  return Decode(ReadFile(path));
}

std::future<std::shared_ptr<TextureAsset>> TextureAsset::Read(const std::filesystem::path & path,
                                                              std::launch policy)
{
  return std::async(policy,
                    [encoded = ReadFile(path)]() mutable
                    {
                      const auto bytes = std::move(encoded);
                      return Decode(bytes);
                    });
}

std::shared_ptr<TextureAsset> TextureAsset::Decode(std::span<const std::uint8_t> encoded)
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

  return std::shared_ptr<TextureAsset>(new TextureAsset(static_cast<std::uint32_t>(width),
                                                        static_cast<std::uint32_t>(height),
                                                        std::move(pixels)));
}
} // namespace Assets
