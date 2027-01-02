//=========================================
/// \file TextureCache.cpp
/// \brief Resolves material slots to device-local texture allocations.
//=========================================
#include "TextureCache.hpp"

#include <utility>

#include <GameFramework.hpp>
#include <Render/Textures/Image.hpp>
#include <Render/Textures/TextureSlot.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

//--------------------------------------------
//
// Share matching image and sampler pairs independently of material semantics.
//
//--------------------------------------------
bool TextureCache::TextureKey::operator<(const TextureKey & other) const noexcept
{
  return picture == other.picture ? sampler < other.sampler : picture < other.picture;
}

//--------------------------------------------
//
// The palette belongs to this cache and its device alone.
//
//--------------------------------------------
TextureCache::TextureCache(std::unique_ptr<ITexturePalette> palette)
  : m_palette(std::move(palette))
{
}

//--------------------------------------------
//
// Publish an allocation only when the image has uploaded successfully.
//
//--------------------------------------------
std::optional<TextureHandle> TextureCache::Resolve(const TextureSlot & slot)
{
  if (!m_palette || !slot.picture || slot.picture.GetType() != AssetTypes::Picture)
  {
    return std::nullopt;
  }

  auto [entry, inserted] = m_entries.try_emplace(TextureKey{slot.picture.GetUUID(), slot.sampler});
  std::optional<TextureId> & id = entry->second;
  if (inserted)
  {
    const std::shared_ptr<Image> image = Image::ReadBinary(slot.picture.GetPath());
    if (image)
    {
      const std::optional<TextureId> allocation =
        m_palette->Create(image->Width(), image->Height(), slot.sampler);
      if (allocation)
      {
        if (m_palette->Upload(*allocation, image->Format(), image->Pixels()))
        {
          id = allocation;
        }
        else
        {
          m_palette->Delete(*allocation);
        }
      }
    }
    // A cached empty entry suppresses repeated disk and GPU work after failure.
    if (!id)
    {
      Log(LogMessageType::Error, "Cannot load OpenGL texture ", slot.picture.GetPath());
    }
  }

  if (!id)
  {
    return std::nullopt;
  }
  return m_palette->GetHandle(*id);
}

//--------------------------------------------
//
// A device without a palette still draws untextured and fallback materials.
//
//--------------------------------------------
bool TextureCache::Bind()
{
  return !m_palette || m_palette->Bind();
}

//--------------------------------------------
//
// Discard all cached IDs when their context is lost.
//
//--------------------------------------------
void TextureCache::Abandon() noexcept
{
  if (m_palette)
  {
    m_palette->Abandon();
    m_palette.reset();
  }
  m_entries.clear();
}
} // namespace RenderPluginGL
