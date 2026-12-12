#pragma once

#include <cstdint>
#include <filesystem>
#include <future>
#include <memory>
#include <span>

#include <Assets/Asset.hpp>
#include <Assets/Assets_def.h>

namespace Assets
{
/// @brief Owns an immutable decoded RGBA8 image from the virtual file system.
class ASSETS_API TextureAsset final : public GameFramework::IAssetData
{
public:
  /// @brief Reads and decodes the virtual file, returning an empty pointer on decode failure.
  static std::shared_ptr<TextureAsset> Read(const std::filesystem::path & path);
  /// @brief Reports whether pixel data is available.
  virtual bool IsReadyToUse() const noexcept override;
  /// @brief Returns the image width in pixels.
  std::uint32_t Width() const noexcept;
  /// @brief Returns the image height in pixels.
  std::uint32_t Height() const noexcept;
  /// @brief Returns tightly packed top-to-bottom RGBA8 rows, or an empty view without pixels.
  std::span<const std::uint8_t> Pixels() const noexcept;

private:
  friend class TextureAssetCache;

  /// @brief Reads the virtual file on the caller's thread and schedules decoding of its bytes.
  static std::future<std::shared_ptr<TextureAsset>> Read(const std::filesystem::path & path,
                                                         std::launch policy);
  /// @brief Decodes a self-contained byte buffer without using the virtual file system.
  static std::shared_ptr<TextureAsset> Decode(std::span<const std::uint8_t> encoded);
  using PixelBuffer = std::unique_ptr<std::uint8_t, void (*)(void *)>;

  /// @brief Takes ownership of decoded pixels and their matching deallocator.
  TextureAsset(std::uint32_t width, std::uint32_t height, PixelBuffer pixels) noexcept;

  std::uint32_t m_width;
  std::uint32_t m_height;
  PixelBuffer m_pixels;
};
} // namespace Assets
