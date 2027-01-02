//=========================================
/// \file Texture.cpp
/// \brief Allocates bindless textures and uploads tightly packed image data.
//=========================================
#include "Texture.hpp"

#include <array>
#include <cstdio>
#include <limits>
#include <utility>
#include <vector>

#include <Render/Textures/PixelFormat.hpp>
#include <Render/Textures/SamplerDesc.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

//--------------------------------------------
//
// Report errors before another allocation can inherit a failed operation's status.
//
//--------------------------------------------
bool Texture::CheckErrors() noexcept
{
  bool success = true;
  for (GLenum error = glGetError(); error != GL_NO_ERROR; error = glGetError())
  {
    std::fprintf(stderr, "OpenGL texture operation encountered error 0x%x\n", error);
    success = false;
    // A lost context may report the same error indefinitely.
    if (error == 0x0507) // GL_CONTEXT_LOST (core since 4.5)
    {
      break;
    }
  }
  return success;
}

//--------------------------------------------
//
// Complete immutable storage and sampler state before acquiring the handle.
//
//--------------------------------------------
std::optional<Texture> Texture::Create(uint16_t width, uint16_t height, const SamplerDesc & sampler)
{
  if (!width || !height || !OpenGL::GetActiveOpenGL() || !glGetTextureSamplerHandleARB ||
      !glMakeTextureHandleResidentARB || !glIsTextureHandleResidentARB ||
      !glMakeTextureHandleNonResidentARB)
  {
    return std::nullopt;
  }

  // A stale error from a previous draw must not poison a valid cache entry.
  CheckErrors();
  GLint maxSize = 0;
  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
  if (width > maxSize || height > maxSize)
  {
    return std::nullopt;
  }

  Texture result;
  result.m_width = width;
  result.m_height = height;
  glGenTextures(1, &result.m_texture);
  glGenSamplers(1, &result.m_sampler);
  if (!CheckErrors() || !result.m_texture || !result.m_sampler)
  {
    return std::nullopt;
  }

  GLint previous = 0;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous);
  glBindTexture(GL_TEXTURE_2D, result.m_texture);
  glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, width, height);
  glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous));

  const auto filter = [](TextureFilter mode) -> GLint
  {
    return mode == TextureFilter::Nearest ? GL_NEAREST : GL_LINEAR;
  };
  const auto wrap = [](TextureWrap mode) -> GLint
  {
    switch (mode)
    {
      case TextureWrap::Repeat:
        return GL_REPEAT;
      case TextureWrap::MirroredRepeat:
        return GL_MIRRORED_REPEAT;
      case TextureWrap::ClampToEdge:
        return GL_CLAMP_TO_EDGE;
    }
    return GL_REPEAT;
  };

  glSamplerParameteri(result.m_sampler, GL_TEXTURE_MIN_FILTER, filter(sampler.minFilter));
  glSamplerParameteri(result.m_sampler, GL_TEXTURE_MAG_FILTER, filter(sampler.magFilter));
  glSamplerParameteri(result.m_sampler, GL_TEXTURE_WRAP_S, wrap(sampler.wrapU));
  glSamplerParameteri(result.m_sampler, GL_TEXTURE_WRAP_T, wrap(sampler.wrapV));
  if (!CheckErrors())
  {
    return std::nullopt;
  }

  const GLuint64 handle = glGetTextureSamplerHandleARB(result.m_texture, result.m_sampler);
  if (!CheckErrors() || !handle)
  {
    return std::nullopt;
  }
  glMakeTextureHandleResidentARB(handle);
  if (!CheckErrors() || !glIsTextureHandleResidentARB(handle))
  {
    return std::nullopt;
  }
  result.m_handle = handle;
  return result;
}

//--------------------------------------------
//
// Release resources on the owning context unless they have been abandoned.
//
//--------------------------------------------
Texture::~Texture()
{
  Release();
}

//--------------------------------------------
//
// Transfer the allocation without changing its residency.
//
//--------------------------------------------
Texture::Texture(Texture && other) noexcept
{
  *this = std::move(other);
}

//--------------------------------------------
//
// Retire the previous allocation before taking ownership.
//
//--------------------------------------------
Texture & Texture::operator=(Texture && other) noexcept
{
  if (this != &other)
  {
    Release();
    m_texture = std::exchange(other.m_texture, 0);
    m_sampler = std::exchange(other.m_sampler, 0);
    m_handle = std::exchange(other.m_handle, 0);
    m_width = std::exchange(other.m_width, 0);
    m_height = std::exchange(other.m_height, 0);
  }
  return *this;
}

//--------------------------------------------
//
// Validate the full image and expand grayscale channels to match RGB sampling.
//
//--------------------------------------------
bool Texture::Upload(PixelFormat format, std::span<const std::byte> pixels)
{
  if (!m_handle)
  {
    return false;
  }

  const size_t count = static_cast<size_t>(m_width) * m_height;
  if (count > std::numeric_limits<size_t>::max() / 4)
  {
    return false;
  }

  size_t channels = 0;
  switch (format)
  {
    case PixelFormat::Gray8:
      channels = 1;
      break;
    case PixelFormat::GrayAlpha8:
      channels = 2;
      break;
    case PixelFormat::RGB8:
      channels = 3;
      break;
    case PixelFormat::RGBA8:
      channels = 4;
      break;
  }
  if (!channels || pixels.size() != count * channels)
  {
    return false;
  }

  std::vector<std::byte> expanded;
  if (channels < 3)
  {
    expanded.resize(count * 4);
    for (size_t i = 0; i < count; ++i)
    {
      const std::byte gray = pixels[i * channels];
      expanded[4 * i] = gray;
      expanded[4 * i + 1] = gray;
      expanded[4 * i + 2] = gray;
      expanded[4 * i + 3] = channels == 2 ? pixels[i * channels + 1] : std::byte{255};
    }
    pixels = expanded;
  }

  // Client pointers would otherwise be interpreted as offsets into a bound unpack buffer.
  CheckErrors();
  GLint previousTexture = 0;
  GLint previousBuffer = 0;
  glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
  glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &previousBuffer);
  glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
  glBindTexture(GL_TEXTURE_2D, m_texture);

  constexpr std::array<GLenum, 4> settings{GL_UNPACK_ALIGNMENT, GL_UNPACK_ROW_LENGTH,
                                           GL_UNPACK_SKIP_ROWS, GL_UNPACK_SKIP_PIXELS};
  std::array<GLint, settings.size()> previous{};
  for (size_t i = 0; i < settings.size(); ++i)
  {
    glGetIntegerv(settings[i], &previous[i]);
    glPixelStorei(settings[i], settings[i] == GL_UNPACK_ALIGNMENT ? 1 : 0);
  }
  const GLenum source = channels == 3 ? GL_RGB : GL_RGBA;
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, source, GL_UNSIGNED_BYTE,
                  pixels.data());

  for (size_t i = 0; i < settings.size(); ++i)
  {
    glPixelStorei(settings[i], previous[i]);
  }
  glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
  glBindBuffer(GL_PIXEL_UNPACK_BUFFER, static_cast<GLuint>(previousBuffer));
  return CheckErrors();
}

//--------------------------------------------
//
// Return the resident texture and sampler pair.
//
//--------------------------------------------
GLuint64 Texture::GetHandle() const noexcept
{
  return m_handle;
}

//--------------------------------------------
//
// Report the allocated column count.
//
//--------------------------------------------
uint16_t Texture::Width() const noexcept
{
  return m_width;
}

//--------------------------------------------
//
// Report the allocated row count.
//
//--------------------------------------------
uint16_t Texture::Height() const noexcept
{
  return m_height;
}

//--------------------------------------------
//
// End residency before deleting either object referenced by the handle.
//
//--------------------------------------------
void Texture::Release() noexcept
{
  if (m_handle)
  {
    glMakeTextureHandleNonResidentARB(m_handle);
  }
  if (m_texture)
  {
    glDeleteTextures(1, &m_texture);
  }
  if (m_sampler)
  {
    glDeleteSamplers(1, &m_sampler);
  }
  Abandon();
}

//--------------------------------------------
//
// Drop all ownership after losing the device context.
//
//--------------------------------------------
void Texture::Abandon() noexcept
{
  m_handle = 0;
  m_texture = 0;
  m_sampler = 0;
  m_width = 0;
  m_height = 0;
}
} // namespace RenderPluginGL
