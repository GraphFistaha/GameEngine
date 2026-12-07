#pragma once

#include <filesystem>
#include <memory>
#include <span>
#include <vector>

#include <Assets/Asset.hpp>
#include <assets_export.h>

namespace Assets
{
/// @brief Owns an immutable decoded RGBA8 image from the virtual file system.
class ASSETS_EXPORT TextureAsset final : public GameFramework::IAssetData
{
public:
  /// @brief Reads and decodes the virtual file, returning an empty pointer on decode failure.
  static std::shared_ptr<TextureAsset> Read(const std::filesystem::path & path);
  /// @brief Reports whether pixel data is available.
  virtual bool IsReadyToUse() const noexcept override;
  /// @brief Returns the image width in pixels.
  unsigned Width() const noexcept;
  /// @brief Returns the image height in pixels.
  unsigned Height() const noexcept;
  /// @brief Returns tightly packed RGBA8 rows in the source image's top-to-bottom order.
  std::span<const unsigned char> Pixels() const noexcept;

private:
  friend class TextureAssetCache;

  /// @brief Reads encoded file bytes on the caller's file-system thread.
  static std::vector<unsigned char> ReadEncoded(const std::filesystem::path & path);
  /// @brief Decodes a self-contained byte buffer without using the virtual file system.
  static std::shared_ptr<TextureAsset> Decode(std::span<const unsigned char> encoded);
  using PixelBuffer = std::unique_ptr<unsigned char, void (*)(void *)>;

  /// @brief Takes ownership of decoded pixels and their matching deallocator.
  TextureAsset(unsigned width, unsigned height, PixelBuffer pixels) noexcept;

  unsigned m_width;
  unsigned m_height;
  PixelBuffer m_pixels;
};
} // namespace Assets
