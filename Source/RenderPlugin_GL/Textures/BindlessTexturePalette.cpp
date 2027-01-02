//=========================================
/// \file BindlessTexturePalette.cpp
/// \brief Owns resident textures on one OpenGL context.
//=========================================
#include "BindlessTexturePalette.hpp"

#include <limits>
#include <utility>

namespace RenderPluginGL
{
//--------------------------------------------
//
// Retire submitted draws once before the resident texture owners are destroyed.
//
//--------------------------------------------
BindlessTexturePalette::~BindlessTexturePalette()
{
  if (m_textures.size() > m_freeIndices.size() + 1)
  {
    glFinish();
  }
}

//--------------------------------------------
//
// Check both the index and its allocation before accessing a texture.
//
//--------------------------------------------
bool BindlessTexturePalette::IsValid(TextureId id) const noexcept
{
  return id != InvalidTextureId && id < m_textures.size() && m_textures[id].has_value();
}

//--------------------------------------------
//
// Allocate the texture before consuming a free index.
//
//--------------------------------------------
std::optional<TextureId> BindlessTexturePalette::Create(uint16_t width, uint16_t height,
                                                        const GameFramework::SamplerDesc & sampler)
{
  if (m_textures.empty())
  {
    return std::nullopt;
  }
  std::optional<Texture> texture = Texture::Create(width, height, sampler);
  if (!texture)
  {
    return std::nullopt;
  }

  if (!m_freeIndices.empty())
  {
    const TextureId id = m_freeIndices.back();
    m_freeIndices.pop_back();
    m_textures[id] = std::move(texture);
    return id;
  }

  if (m_textures.size() > std::numeric_limits<TextureId>::max())
  {
    return std::nullopt;
  }
  const TextureId id = static_cast<TextureId>(m_textures.size());
  m_textures.push_back(std::move(texture));
  return id;
}

//--------------------------------------------
//
// Update pixels without changing the resident handle.
//
//--------------------------------------------
bool BindlessTexturePalette::Upload(TextureId id, GameFramework::PixelFormat format,
                                    std::span<const std::byte> pixels)
{
  return IsValid(id) && m_textures[id]->Upload(format, pixels);
}

//--------------------------------------------
//
// GLSL sampler constructors expect the low word in x and the high word in y.
//
//--------------------------------------------
TextureHandle BindlessTexturePalette::GetHandle(TextureId id) const noexcept
{
  const GLuint64 handle = IsValid(id) ? m_textures[id]->GetHandle() : 0;
  return {static_cast<uint32_t>(handle), static_cast<uint32_t>(handle >> 32u)};
}

//--------------------------------------------
//
// Reclaim an unpublished allocation or one whose last draw has completed.
//
//--------------------------------------------
void BindlessTexturePalette::Delete(TextureId id)
{
  if (IsValid(id))
  {
    m_freeIndices.push_back(id);
    m_textures[id].reset();
  }
}

//--------------------------------------------
//
// Resident handles travel with instance data and need no texture-unit bindings.
//
//--------------------------------------------
bool BindlessTexturePalette::Bind()
{
  return true;
}

//--------------------------------------------
//
// Forget all names after context loss without waiting on the unavailable device.
//
//--------------------------------------------
void BindlessTexturePalette::Abandon() noexcept
{
  for (std::optional<Texture> & texture : m_textures)
  {
    if (texture)
    {
      texture->Abandon();
    }
  }
  m_textures.clear();
  m_freeIndices.clear();
}
} // namespace RenderPluginGL
