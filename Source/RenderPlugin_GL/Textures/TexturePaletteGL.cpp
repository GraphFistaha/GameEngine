#include "TexturePaletteGL.hpp"

namespace RenderPluginGL
{
namespace
{
/// @brief Converts an asset wrap mode to its GL sampler parameter.
GLint WrapMode(Assets::MaterialAsset::Wrap wrap) noexcept
{
  using Wrap = Assets::MaterialAsset::Wrap;
  switch (wrap)
  {
    case Wrap::Repeat:
      return GL_REPEAT;
    case Wrap::MirroredRepeat:
      return GL_MIRRORED_REPEAT;
    case Wrap::ClampToEdge:
      return GL_CLAMP_TO_EDGE;
  }
  return GL_CLAMP_TO_EDGE;
}

/// @brief Converts a single-level asset filter to its GL sampler parameter.
GLint FilterMode(Assets::MaterialAsset::Filter filter) noexcept
{
  return filter == Assets::MaterialAsset::Filter::Nearest ? GL_NEAREST : GL_LINEAR;
}
} // namespace

bool TexturePaletteGL::TextureData::HasValidPixels() const noexcept
{
  constexpr unsigned BytesPerPixel = 4;
  return width && height && rgba.size() % BytesPerPixel == 0 &&
         std::uint64_t(width) * height == rgba.size() / BytesPerPixel;
}

TexturePaletteGL::TexturePaletteGL(const GladGLContext & gl, const bool & contextAlive) noexcept
  : m_samplerGL(gl)
  , m_samplerContextAlive(contextAlive)
{
}

TexturePaletteGL::~TexturePaletteGL()
{
  if (m_samplerContextAlive)
  {
    for (const auto & [settings, sampler] : m_samplers)
      m_samplerGL.DeleteSamplers(1, &sampler);
  }
}

GLuint TexturePaletteGL::GetSampler(const Sampler & settings)
{
  if (const auto entry = m_samplers.find(settings); entry != m_samplers.end())
    return entry->second;

  const auto & gl = m_samplerGL;
  if (gl.GetError() != GL_NO_ERROR)
    return 0;

  const auto entry = m_samplers.try_emplace(settings, 0).first;
  GLuint sampler = 0;
  gl.GenSamplers(1, &sampler);
  if (sampler)
  {
    gl.SamplerParameteri(sampler, GL_TEXTURE_WRAP_S, WrapMode(settings.wrapS));
    gl.SamplerParameteri(sampler, GL_TEXTURE_WRAP_T, WrapMode(settings.wrapT));
    gl.SamplerParameteri(sampler, GL_TEXTURE_MIN_FILTER, FilterMode(settings.minFilter));
    gl.SamplerParameteri(sampler, GL_TEXTURE_MAG_FILTER, FilterMode(settings.magFilter));
    if (gl.GetError() == GL_NO_ERROR)
    {
      entry->second = sampler;
      return sampler;
    }
    gl.DeleteSamplers(1, &sampler);
  }
  m_samplers.erase(entry);
  return 0;
}
} // namespace RenderPluginGL
