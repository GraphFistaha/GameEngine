#include "CubePipeline.hpp"

#include <stdexcept>
#include <utility>

#include <Assets/MaterialAssetCache.hpp>
#include <Assets/TextureAssetCache.hpp>
#include <GameFramework.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

CubePipeline::CubePipeline(const GladGLContext & gl, std::filesystem::path material,
                           TexturePaletteGL * palette, bool bindless)
  : m_gl(gl)
  , m_program(gl)
  , m_materialPath(std::move(material))
  , m_palette(palette)
  , m_bindless(bindless)
{
  InitShaders(false);
  m_gl.GenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for CubePipeline");
}

CubePipeline::~CubePipeline()
{
  if (m_vao)
    m_gl.DeleteVertexArrays(1, &m_vao);
}

const Program * CubePipeline::GetLinkedProgram(const GladGLContext & gl) const noexcept
{
  return &m_gl == &gl && m_program ? &m_program : nullptr;
}

void CubePipeline::Abandon() noexcept
{
  m_program.Abandon();
  m_vao = 0;
}

void CubePipeline::Invalidate()
{
  InitShaders(true);
}

void CubePipeline::InitShaders(bool reloadMaterial)
{
  std::filesystem::path fragment = "RenderPluginGLData/Shaders/Fallback.frag";
  std::optional<Assets::MaterialAsset::Texture> texture;
  if (!m_materialPath.empty())
  {
    const auto * asset = GetAssetsRegistry().GetAsset(m_materialPath);
    auto * cache = GetAssetCacheRegistry().Get<Assets::MaterialAssetCache>();
    if (!cache)
      return;
    const auto material =
      reloadMaterial ? cache->Reload(asset) : cache->Load<Assets::MaterialAsset>(asset, false);
    if (!material)
      return;
    fragment = material->GetFragmentShader();
    texture = material->GetTexture();
    if (!texture)
      fragment.replace_extension(".gl.frag");
    else
      fragment.replace_extension(m_bindless ? ".bindless.gl.frag" : ".array.gl.frag");
  }

  Program candidate(m_gl);
  if (!candidate.AttachShader("RenderPluginGLData/Shaders/Cube.vert").AttachShader(fragment).Link())
    return;

  m_program = std::move(candidate);

  if (!texture || !m_texture || texture->path != m_texture->path)
    m_textureId.reset();
  m_texture = std::move(texture);
  m_textureUniform = m_program.UniformLocation("uTextureId");
  m_model = m_program.UniformLocation("uModel");
  m_view = m_program.UniformLocation("uView");
  m_projection = m_program.UniformLocation("uProjection");
}

bool CubePipeline::BindTexture()
{
  if (!m_palette)
    return false;

  if (!m_textureId)
  {
    const auto * asset = GetAssetsRegistry().GetAsset(m_texture->path);
    if (!asset)
      return false;
    m_textureAsset = asset->GetUUID();
    m_textureId = m_palette->GetTextureId(m_textureAsset);
    if (!m_textureId)
    {
      auto * cache = GetAssetCacheRegistry().Get<Assets::TextureAssetCache>();
      const auto image = cache ? cache->Load<Assets::TextureAsset>(asset) : nullptr;
      if (!image)
        return false;
      const Render::TexturePalette::TextureData data{image->Width(), image->Height(),
                                                    image->Pixels()};
      m_textureId = m_palette->UploadTexture(m_textureAsset, data);
    }
  }
  if (!m_textureId ||
      !m_palette->BindSampled(*this, {"uPalette", 0, m_textureId}, m_textureAsset,
                              m_texture->sampler))
    return false;
  if (!m_bindless)
    m_gl.Uniform1ui(m_textureUniform, static_cast<GLuint>(*m_textureId));
  return true;
}

bool CubePipeline::Draw(const Render::Cube & cube, const Mat4f & view, const Mat4f & projection)
{
  if (!m_program || (m_texture && !BindTexture()))
    return false;

  m_gl.BindVertexArray(m_vao);
  m_program.Bind();
  m_gl.Enable(GL_DEPTH_TEST);
  m_gl.UniformMatrix4fv(m_model, 1, GL_FALSE, cube.GetTransform().m);
  m_gl.UniformMatrix4fv(m_view, 1, GL_FALSE, view.m);
  m_gl.UniformMatrix4fv(m_projection, 1, GL_FALSE, projection.m);
  m_gl.DrawArrays(GL_TRIANGLES, 0, 36);
  return true;
}
} // namespace RenderPluginGL
