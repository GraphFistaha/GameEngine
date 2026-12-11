#include "ArrayTexturePalette.hpp"

#include <algorithm>
#include <bit>

#include <RenderPlugin_GL/Render3D/CubePipeline.hpp>
#include <RenderPlugin_GL/Textures/TextureAllocator.hpp>
#include <RenderPlugin_GL/Textures/TextureUploadState.hpp>

namespace RenderPluginGL
{
ArrayTexturePalette::ArrayTexturePalette(const GladGLContext & gl, const bool & contextAlive)
  : TexturePaletteGL(gl, contextAlive)
  , m_gl(gl)
  , m_contextAlive(contextAlive)
{
  GLint size = 0;
  GLint units = 0;
  gl.GetIntegerv(GL_MAX_TEXTURE_SIZE, &size);
  gl.GetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &units);
  gl.GetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &m_maxLayers);
  m_maxSize = std::min(static_cast<unsigned>(size), MinSide << (BucketCount - 1));
  m_textureUnits = static_cast<unsigned>(units);
}

ArrayTexturePalette::~ArrayTexturePalette()
{
  if (m_contextAlive)
  {
    for (const auto & bucket : m_buckets)
      m_gl.DeleteTextures(1, &bucket.texture);
  }
}

bool ArrayTexturePalette::BindToPipeline(GameFramework::Render::RenderPipeline & pipeline,
                                         const Binding & binding) const
{
  return Bind(pipeline, binding, 0);
}

bool ArrayTexturePalette::BindSampled(GameFramework::Render::RenderPipeline & pipeline,
                                      Binding binding, const GameFramework::Uuid &,
                                      const Sampler & settings)
{
  const auto sampler = GetSampler(settings);
  return sampler && Bind(pipeline, binding, sampler);
}

bool ArrayTexturePalette::Bind(GameFramework::Render::RenderPipeline & pipeline,
                                const Binding & binding, GLuint sampler) const
{
  const auto * cube = dynamic_cast<const CubePipeline *>(&pipeline);
  const auto * program = cube ? cube->GetLinkedProgram(m_gl) : nullptr;
  if (!program || !binding.sampler || m_textureUnits < BucketCount ||
      binding.firstSlot > m_textureUnits - BucketCount)
    return false;

  const GLint location = program->UniformLocation(binding.sampler);
  if (location < 0 || m_gl.GetError() != GL_NO_ERROR)
    return false;

  program->Bind();
  GLint activeUnit = 0;
  m_gl.GetIntegerv(GL_ACTIVE_TEXTURE, &activeUnit);
  std::array<GLint, BucketCount> slots;
  for (unsigned index = 0; index < BucketCount; ++index)
  {
    const auto slot = binding.firstSlot + index;
    slots[index] = static_cast<GLint>(slot);
    m_gl.ActiveTexture(GL_TEXTURE0 + slot);
    m_gl.BindTexture(GL_TEXTURE_2D_ARRAY, m_buckets[index].texture);
    m_gl.BindSampler(slot, sampler);
  }
  m_gl.ActiveTexture(static_cast<GLenum>(activeUnit));
  m_gl.Uniform1iv(location, BucketCount, slots.data());
  return m_gl.GetError() == GL_NO_ERROR;
}

std::optional<ArrayTexturePalette::TextureId> ArrayTexturePalette::UploadTexture(
  const GameFramework::Uuid & asset, TextureData data)
{
  if (asset.IsNull())
    return std::nullopt;
  if (const auto id = GetTextureId(asset))
    return id;
  if (data.width != data.height || data.width < MinSide || data.width > m_maxSize ||
      !std::has_single_bit(data.width) || !data.HasValidPixels() || m_gl.GetError() != GL_NO_ERROR)
    return std::nullopt;

  const auto entry = m_ids.try_emplace(asset).first;
  const auto id = UploadLayer(data);
  if (id)
    entry->second = *id;
  else
    m_ids.erase(entry);
  return id;
}

std::optional<ArrayTexturePalette::TextureId> ArrayTexturePalette::GetTextureId(
  const GameFramework::Uuid & asset) const
{
  const auto entry = m_ids.find(asset);
  if (entry == m_ids.end())
    return std::nullopt;
  return entry->second;
}

std::optional<ArrayTexturePalette::TextureId> ArrayTexturePalette::UploadLayer(
  TextureData data) noexcept
{
  const auto index = std::countr_zero(data.width) - std::countr_zero(MinSide);
  auto & bucket = m_buckets[index];
  if (bucket.layers == bucket.capacity)
  {
    if (bucket.capacity == m_maxLayers)
      return std::nullopt;
    const auto capacity =
      std::max(1, bucket.capacity + std::min(bucket.capacity, m_maxLayers - bucket.capacity));
    const auto replacement = Grow(bucket, capacity, data);
    if (!replacement)
      return std::nullopt;
    m_gl.DeleteTextures(1, &bucket.texture);
    bucket.texture = replacement;
    bucket.capacity = capacity;
  }
  else
  {
    const TextureUploadState state(m_gl, GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BINDING_2D_ARRAY);
    m_gl.BindTexture(GL_TEXTURE_2D_ARRAY, bucket.texture);
    m_gl.TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, bucket.layers, data.width, data.height, 1,
                       GL_RGBA, GL_UNSIGNED_BYTE, data.rgba.data());
    if (m_gl.GetError() != GL_NO_ERROR)
      return std::nullopt;
  }

  return (static_cast<TextureId>(bucket.layers++) << BucketBits) | index;
}

GLuint ArrayTexturePalette::Grow(const Bucket & bucket, GLsizei capacity,
                                 TextureData data) const noexcept
{
  GLuint texture = 0;
  m_gl.GenTextures(1, &texture);
  const TextureParams params{.target = GL_TEXTURE_2D_ARRAY,
                             .width = static_cast<GLsizei>(data.width),
                             .height = static_cast<GLsizei>(data.height),
                             .layers = capacity};
  if (AllocTexture(m_gl, texture, params) &&
      (bucket.layers == 0 || CopyLayers(bucket, texture, data.width)))
  {
    const TextureUploadState state(m_gl, GL_TEXTURE_2D_ARRAY, GL_TEXTURE_BINDING_2D_ARRAY);
    m_gl.BindTexture(GL_TEXTURE_2D_ARRAY, texture);
    m_gl.TexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, bucket.layers, data.width, data.height, 1,
                       GL_RGBA, GL_UNSIGNED_BYTE, data.rgba.data());
    if (m_gl.GetError() == GL_NO_ERROR)
      return texture;
  }
  m_gl.DeleteTextures(1, &texture);
  return 0;
}

bool ArrayTexturePalette::CopyLayers(const Bucket & source, GLuint destination,
                                     GLsizei side) const noexcept
{
  GLint readBinding = 0;
  GLint drawBinding = 0;
  m_gl.GetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readBinding);
  m_gl.GetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawBinding);
  const auto scissor = m_gl.IsEnabled(GL_SCISSOR_TEST);

  GLuint framebuffers[2]{};
  m_gl.GenFramebuffers(2, framebuffers);
  bool copied = framebuffers[0] && framebuffers[1];
  if (copied)
  {
    m_gl.BindFramebuffer(GL_READ_FRAMEBUFFER, framebuffers[0]);
    m_gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, framebuffers[1]);
    m_gl.ReadBuffer(GL_COLOR_ATTACHMENT0);
    m_gl.DrawBuffer(GL_COLOR_ATTACHMENT0);
    m_gl.Disable(GL_SCISSOR_TEST);

    for (GLint layer = 0; layer < source.layers && copied; ++layer)
    {
      m_gl.FramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, source.texture, 0,
                                   layer);
      m_gl.FramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, destination, 0,
                                   layer);
      copied = m_gl.CheckFramebufferStatus(GL_READ_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE &&
               m_gl.CheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
      if (copied)
      {
        m_gl.BlitFramebuffer(0, 0, side, side, 0, 0, side, side, GL_COLOR_BUFFER_BIT, GL_NEAREST);
        copied = m_gl.GetError() == GL_NO_ERROR;
      }
    }
  }

  if (scissor)
    m_gl.Enable(GL_SCISSOR_TEST);
  m_gl.BindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(readBinding));
  m_gl.BindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<GLuint>(drawBinding));
  m_gl.DeleteFramebuffers(2, framebuffers);
  const auto error = m_gl.GetError();
  return copied && error == GL_NO_ERROR;
}
} // namespace RenderPluginGL
