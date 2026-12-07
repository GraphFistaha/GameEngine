#include "BindlessTexturePalette.hpp"

#include <RenderPlugin_GL/Program.hpp>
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
  for (const auto & [handle, texture] : m_textures)
  {
    m_gl.MakeTextureHandleNonResidentARB(handle);
    m_gl.DeleteTextures(1, &texture);
  }
}

bool BindlessTexturePalette::IsSupported(const GladGLContext & gl) noexcept
{
  return gl.ARB_bindless_texture && gl.GetTextureHandleARB && gl.MakeTextureHandleResidentARB &&
         gl.MakeTextureHandleNonResidentARB && gl.UniformHandleui64ARB;
}

bool BindlessTexturePalette::BindToPipeline(GameFramework::Render::RenderPipeline & pipeline,
                                            const Binding & binding) const
{
  const auto * program = GetPaletteProgram(pipeline, m_gl);
  if (!program || !binding.sampler || !binding.texture || !m_textures.contains(*binding.texture))
    return false;
  const auto location = program->UniformLocation(binding.sampler);
  if (location < 0 || m_gl.GetError() != GL_NO_ERROR)
    return false;
  program->Bind();
  m_gl.UniformHandleui64ARB(location, *binding.texture);
  return m_gl.GetError() == GL_NO_ERROR;
}

std::optional<BindlessTexturePalette::TextureId> BindlessTexturePalette::UploadTexture(
  const GameFramework::Uuid & asset, TextureData data)
{
  return m_keys.Store(asset, [&] { return Upload(data); });
}

std::optional<BindlessTexturePalette::TextureId> BindlessTexturePalette::UploadTexture(
  const std::filesystem::path & path, TextureData data)
{
  return m_keys.Store(path, [&] { return Upload(data); });
}

std::optional<BindlessTexturePalette::TextureId> BindlessTexturePalette::GetTextureId(
  const GameFramework::Uuid & asset) const
{
  return m_keys.Get(asset);
}

std::optional<BindlessTexturePalette::TextureId> BindlessTexturePalette::Upload(TextureData data)
{
  if (!IsValidTexture(data, m_maxSize) || m_gl.GetError() != GL_NO_ERROR)
    return std::nullopt;

  const TextureUploadState state(m_gl, GL_TEXTURE_2D, GL_TEXTURE_BINDING_2D);
  GLuint texture = 0;
  m_gl.GenTextures(1, &texture);
  if (!texture)
    return std::nullopt;
  m_gl.BindTexture(GL_TEXTURE_2D, texture);
  SetPaletteTextureParameters(m_gl, GL_TEXTURE_2D);
  m_gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, data.width, data.height, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                  data.rgba.data());
  const auto handle = m_gl.GetError() == GL_NO_ERROR ? m_gl.GetTextureHandleARB(texture) : 0;
  if (handle)
  {
    try
    {
      m_textures.emplace(handle, texture);
    }
    catch (...)
    {
      m_gl.DeleteTextures(1, &texture);
      throw;
    }
    m_gl.MakeTextureHandleResidentARB(handle);
    if (m_gl.GetError() == GL_NO_ERROR)
      return handle;
    m_textures.erase(handle);
  }
  else
    m_gl.GetError();

  m_gl.DeleteTextures(1, &texture);
  return std::nullopt;
}
} // namespace RenderPluginGL
