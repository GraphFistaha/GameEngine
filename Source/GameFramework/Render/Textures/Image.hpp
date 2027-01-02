//=========================================
/// \file    Image.hpp
/// \brief   Decoded picture assets from virtual binary streams.
//=========================================
#pragma once

#include <GameFramework_def.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <vector>

#include <Assets/Asset.hpp>
#include <Files/FileStream.hpp>
#include <Render/Textures/PixelFormat.hpp>

namespace GameFramework
{
/// Owns tightly packed image pixels, ordered from the top row down.
class GAME_FRAMEWORK_API Image final : public IAssetData
{
public:
  /// Creates an empty destination for binary stream reads.
  Image() = default;

  /// Decodes a virtual file, returning null if opening or decoding fails.
  static std::shared_ptr<Image> ReadBinary(const std::filesystem::path & path);
  /// Reads one image from the remaining stream and returns its encoded byte count.
  /// On failure returns zero and leaves the destination unchanged.
  static size_t ReadBinary(IBinaryFileReader & stream, Image & image);

  /// Returns the number of columns in pixels.
  uint16_t Width() const noexcept;
  /// Returns the number of rows in pixels.
  uint16_t Height() const noexcept;
  /// Identifies the layout of each decoded pixel.
  PixelFormat Format() const noexcept;
  /// Borrows the pixels until the image is replaced or destroyed.
  std::span<const std::byte> Pixels() const noexcept;

private:
  uint16_t m_width = 0;
  uint16_t m_height = 0;
  PixelFormat m_format = PixelFormat::RGBA8;
  std::vector<std::byte> m_pixels;
};
} // namespace GameFramework
