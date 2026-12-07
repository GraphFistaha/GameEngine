#include "BindlessTexturePalette.hpp"

#include <RenderPlugin_GL/Render3D/CubePipeline.hpp>
#include <RenderPlugin_GL/Textures/TextureAllocator.hpp>
#include <RenderPlugin_GL/Textures/TextureUploadState.hpp>

namespace RenderPluginGL
{
BindlessTexturePalette::BindlessTexturePalette(const GladGLContext & gl, const bool & contextAlive)
  : m_gl(gl)
  , m_contextAlive(contextAlive)
{
  GLint size = 0;
  gl.GetIntegerv(GL_MAX_TEXTURE_SIZE, &size);
  m_maxSize = static_cast<unsigned>(size);
}

BindlessTexturePalette::~BindlessTexturePalette()
{
  if (!m_contextAlive || m_textures.empty())
    return;
  m_gl.Finish();
  for (const auto & [asset, texture] : m_textures)
  {
    m_gl.MakeTextureHandleNonResidentARB(texture.handle);
    m_gl.DeleteTextures(1, &texture.name);
  }
}

bool BindlessTexturePalette::IsSupported(const GladGLContext & gl) noexcept
{
  return gl.ARB_bindless_texture && gl.GetTextureHandleARB && gl.MakeTextureHandleResidentARB &&
         gl.MakeTextureHandleNonResidentARB && gl.IsTextureHandleResidentARB &&
         gl.UniformHandleui64ARB;
}

bool BindlessTexturePalette::BindToPipeline(GameFramework::Render::RenderPipeline & pipeline,
                                            const Binding & binding) const
{
  const auto * cube = dynamic_cast<const CubePipeline *>(&pipeline);
  const auto * program = cube ? cube->GetLinkedProgram(m_gl) : nullptr;
  if (!program || !binding.sampler || !binding.texture || !*binding.texture)
    return false;
  const auto location = program->UniformLocation(binding.sampler);
  if (location < 0 || m_gl.GetError() != GL_NO_ERROR)
    return false;
  const auto resident = m_gl.IsTextureHandleResidentARB(*binding.texture);
  if (m_gl.GetError() != GL_NO_ERROR || !resident)
    return false;
  program->Bind();
  m_gl.UniformHandleui64ARB(location, *binding.texture);
  return m_gl.GetError() == GL_NO_ERROR;
}

std::optional<BindlessTexturePalette::TextureId> BindlessTexturePalette::UploadTexture(
  const GameFramework::Uuid & asset, TextureData data)
{
  if (asset.IsNull())
    return std::nullopt;
  if (const auto id = GetTextureId(asset))
    return id;
  if (data.width > m_maxSize || data.height > m_maxSize || !data.HasValidPixels() ||
      m_gl.GetError() != GL_NO_ERROR)
    return std::nullopt;

  const auto entry = m_textures.try_emplace(asset).first;
  auto & texture = entry->second;
  if (Upload(data, texture))
    return texture.handle;
  m_gl.DeleteTextures(1, &texture.name);
  m_textures.erase(entry);
  return std::nullopt;
}

std::optional<BindlessTexturePalette::TextureId> BindlessTexturePalette::GetTextureId(
  const GameFramework::Uuid & asset) const
{
  const auto entry = m_textures.find(asset);
  if (entry == m_textures.end())
    return std::nullopt;
  return entry->second.handle;
}

bool BindlessTexturePalette::Upload(TextureData data, TextureObject & texture) noexcept
{
  m_gl.GenTextures(1, &texture.name);
  const TextureParams params{.width = static_cast<GLsizei>(data.width),
                             .height = static_cast<GLsizei>(data.height)};
  if (!AllocTexture(m_gl, texture.name, params))
    return false;

  {
    const TextureUploadState state(m_gl, GL_TEXTURE_2D, GL_TEXTURE_BINDING_2D);
    m_gl.BindTexture(GL_TEXTURE_2D, texture.name);
    m_gl.TexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, params.width, params.height, GL_RGBA,
                       GL_UNSIGNED_BYTE, data.rgba.data());
    if (m_gl.GetError() != GL_NO_ERROR)
      return false;
  }

  texture.handle = m_gl.GetTextureHandleARB(texture.name);
  if (m_gl.GetError() != GL_NO_ERROR || !texture.handle)
    return false;
  m_gl.MakeTextureHandleResidentARB(texture.handle);
  return m_gl.GetError() == GL_NO_ERROR;
}
} // namespace RenderPluginGL
