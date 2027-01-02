//=========================================
/// \file Test_Image.cpp
/// \brief Exercises picture assets through VFS and binary streams.
//=========================================
#include <algorithm>
#include <array>
#include <concepts>
#include <filesystem>
#include <fstream>
#include <memory>
#include <span>

#include <catch2/catch_test_macros.hpp>
#include <Files/FileManager.hpp>
#include <Render/Textures/Image.hpp>

namespace
{
using namespace GameFramework;

static_assert(BinaryReadable<Image>);
static_assert(std::derived_from<Image, IAssetData>);

//--------------------------------------------
//
// Decode color and luminance files through both binary interfaces.
//
// 1. Mount 1x2 grayscale, grayscale-alpha, RGB and RGBA TGA images plus a broken header.
// 2. Read each virtual path and check dimensions, channels, alpha and top-down order.
// 3. Read the same files through ReadValue and verify the encoded byte count.
// 4. Try replacing each image with a broken header or missing TGA row and verify its pixels survive.
//
//--------------------------------------------
TEST_CASE("Image preserves pixel channels and rejects invalid input", "[Image][Textures]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "ImageFiles";
  std::filesystem::create_directories(root);
  constexpr std::array formats{PixelFormat::Gray8, PixelFormat::GrayAlpha8, PixelFormat::RGB8,
                               PixelFormat::RGBA8};
  constexpr std::array names{"Gray.tga", "GrayAlpha.tga", "RGB.tga", "RGBA.tga"};
  constexpr unsigned char expected[][8] = {{10, 20},
                                           {10, 40, 20, 50},
                                           {10, 11, 12, 20, 21, 22},
                                           {10, 11, 12, 40, 20, 21, 22, 50}};
  constexpr unsigned char encoded[][8] = {{10, 20},
                                          {10, 40, 20, 50},
                                          {12, 11, 10, 22, 21, 20},
                                          {12, 11, 10, 40, 22, 21, 20, 50}};
  for (size_t i = 0; i < names.size(); ++i)
  {
    unsigned char header[18]{};
    header[2] = i < 2 ? 3 : 2;
    header[12] = 1;
    header[14] = 2;
    header[16] = static_cast<unsigned char>(8 * (i + 1));
    header[17] = i % 2 ? 0x28 : 0x20;
    std::ofstream file(root / names[i], std::ios::binary);
    file.write(reinterpret_cast<const char *>(header), sizeof(header));
    file.write(reinterpret_cast<const char *>(encoded[i]), 2 * (i + 1));
    REQUIRE(file.good());
  }
  std::ofstream(root / "Truncated.png", std::ios::binary) << "\x89PNG\r\n\x1a\n";
  std::filesystem::copy_file(root / "RGB.tga", root / "MissingRow.tga",
                             std::filesystem::copy_options::overwrite_existing);
  std::filesystem::resize_file(root / "MissingRow.tga", 18 + 3);
  GetFileManager().Mount("ImageFiles", CreateDirectoryMountPoint(root));

  CHECK_FALSE(Image::ReadBinary("ImageFiles/Absent.png"));
  CHECK_FALSE(Image::ReadBinary("ImageFiles/Truncated.png"));
  CHECK_FALSE(Image::ReadBinary("ImageFiles/MissingRow.tga"));
  for (size_t i = 0; i < names.size(); ++i)
  {
    CAPTURE(names[i]);
    const std::filesystem::path path = std::filesystem::path("ImageFiles") / names[i];
    const std::shared_ptr<Image> image = Image::ReadBinary(path);
    REQUIRE(image);
    CHECK(image->Width() == 1);
    CHECK(image->Height() == 2);
    CHECK(image->Format() == formats[i]);
    const std::span<const std::byte> bytes =
      std::as_bytes(std::span(expected[i]).first(2 * (i + 1)));
    CHECK(std::ranges::equal(image->Pixels(), bytes));

    const BinaryFileReaderUPtr stream = GetFileManager().OpenReadBinary(path);
    REQUIRE(stream);
    Image target;
    REQUIRE(stream->ReadValue(target) == 18 + bytes.size());
    CHECK(std::ranges::equal(target.Pixels(), bytes));

    for (const char * invalid : {"ImageFiles/Truncated.png", "ImageFiles/MissingRow.tga"})
    {
      const BinaryFileReaderUPtr broken = GetFileManager().OpenReadBinary(invalid);
      REQUIRE(broken);
      CHECK(broken->ReadValue(target) == 0);
      CHECK(target.Format() == formats[i]);
      CHECK(std::ranges::equal(target.Pixels(), bytes));
    }
  }
}
} // namespace
