//=========================================
/// \file    Image.cpp
/// \brief   Decodes picture files through the framework binary stream.
//=========================================
#include "Image.hpp"

#include <algorithm>
#include <array>
#include <utility>

#include <Files/FileManager.hpp>

#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 65535
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace GameFramework
{
//--------------------------------------------
//
// Decode an image while the virtual stream remains open.
//
//--------------------------------------------
std::shared_ptr<Image> Image::ReadBinary(const std::filesystem::path & path)
{
  if (path.empty())
  {
    return {};
  }

  const BinaryFileReaderUPtr file = GetFileManager().OpenReadBinary(path);
  if (!file)
  {
    return {};
  }

  auto image = std::make_shared<Image>();
  return file->ReadValue(*image) ? image : nullptr;
}

//--------------------------------------------
//
// Decode the remaining file, committing only after every pixel is available.
//
//--------------------------------------------
size_t Image::ReadBinary(IBinaryFileReader & stream, Image & image)
{
  const size_t start = stream.Tell();
  if (start >= stream.Size() || !std::in_range<std::ptrdiff_t>(stream.Size()))
  {
    return 0;
  }

  // stb_image ignores failed row reads in its uncompressed TGA decoder. Validate
  // the complete payload before it can return an image with uninitialized rows.
  std::array<unsigned char, 18> header{};
  if (stream.Size() - start >= header.size())
  {
    const size_t read = stream.Read(std::as_writable_bytes(std::span(header)));
    stream.Seek(static_cast<std::ptrdiff_t>(start), SeekDirection::Begin);
    if (read != header.size() || stream.Tell() != start)
    {
      return 0;
    }
    if (header[1] == 0 && (header[2] == 2 || header[2] == 3))
    {
      const uint64_t width = header[12] + (header[13] << 8);
      const uint64_t height = header[14] + (header[15] << 8);
      const uint64_t bytes = width * height * ((header[16] + 7) / 8);
      if (header.size() + header[0] + bytes > stream.Size() - start)
      {
        return 0;
      }
    }
  }

  stbi_io_callbacks callbacks{};
  callbacks.read = [](void * user, char * data, int requested)
  {
    auto & reader = *static_cast<IBinaryFileReader *>(user);
    const size_t position = reader.Tell();
    if (requested <= 0 || position >= reader.Size())
    {
      return 0;
    }

    // Reading past EOF would set the stream's fail bit and prevent subsequent seeks.
    const size_t count = std::min(static_cast<size_t>(requested), reader.Size() - position);
    return static_cast<int>(reader.Read(std::as_writable_bytes(std::span(data, count))));
  };
  callbacks.skip = [](void * user, int offset)
  {
    auto & reader = *static_cast<IBinaryFileReader *>(user);
    const size_t position = std::min(reader.Tell(), reader.Size());
    const auto current = static_cast<std::ptrdiff_t>(position);
    const auto remaining = static_cast<std::ptrdiff_t>(reader.Size() - position);
    const auto delta = std::clamp<std::ptrdiff_t>(offset, -current, remaining);
    reader.Seek(current + delta, SeekDirection::Begin);
  };
  callbacks.eof = [](void * user) -> int
  {
    auto & reader = *static_cast<IBinaryFileReader *>(user);
    return reader.Tell() >= reader.Size();
  };

  int width = 0;
  int height = 0;
  int channels = 0;
  const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)>
    decoded(stbi_load_from_callbacks(&callbacks, &stream, &width, &height, &channels, STBI_default),
            stbi_image_free);
  if (!decoded || width <= 0 || height <= 0 || !std::in_range<uint16_t>(width) ||
      !std::in_range<uint16_t>(height) || channels < 1 || channels > 4)
  {
    return 0;
  }

  const uint64_t count = static_cast<uint64_t>(width) * height * channels;
  if (!std::in_range<size_t>(count))
  {
    return 0;
  }

  // stb may buffer past the end marker. The remainder is one complete picture asset.
  if (stream.Tell() != stream.Size())
  {
    stream.Seek(0, SeekDirection::End);
    if (stream.Tell() != stream.Size())
    {
      return 0;
    }
  }

  constexpr PixelFormat formats[] = {PixelFormat::Gray8, PixelFormat::GrayAlpha8, PixelFormat::RGB8,
                                     PixelFormat::RGBA8};
  const auto * pixels = reinterpret_cast<const std::byte *>(decoded.get());
  std::vector<std::byte> bytes(pixels, pixels + count);
  image.m_pixels = std::move(bytes);
  image.m_width = static_cast<uint16_t>(width);
  image.m_height = static_cast<uint16_t>(height);
  image.m_format = formats[channels - 1];
  return stream.Size() - start;
}

//--------------------------------------------
//
// Return decoded width.
//
//--------------------------------------------
uint16_t Image::Width() const noexcept
{
  return m_width;
}

//--------------------------------------------
//
// Return decoded height.
//
//--------------------------------------------
uint16_t Image::Height() const noexcept
{
  return m_height;
}

//--------------------------------------------
//
// Return the original channel layout.
//
//--------------------------------------------
PixelFormat Image::Format() const noexcept
{
  return m_format;
}

//--------------------------------------------
//
// Borrow the tightly packed decoded bytes.
//
//--------------------------------------------
std::span<const std::byte> Image::Pixels() const noexcept
{
  return m_pixels;
}
} // namespace GameFramework
