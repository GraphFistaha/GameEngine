#include "CubePipeline.hpp"

#include <stdexcept>
#include <utility>

#include <Assets/TextureAssetCache.hpp>
#include <GameFramework.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

CubePipeline::CubePipeline(const GladGLContext & gl, std::filesystem::path material,
                           Render::TexturePalette * palette, bool bindless)
  : m_gl(gl)
  , m_program(gl)
  , m_materialPath(std::move(material))
  , m_palette(palette)
  , m_bindless(bindless)
{
  InitShaders();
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
  InitShaders();
}

void CubePipeline::InitShaders()
{
  std::filesystem::path fragment = "RenderPluginGLData/Shaders/Fallback.frag";
  std::filesystem::path texturePath;
  if (!m_materialPath.empty())
  {
    const auto file = GetFileManager().OpenReadText(m_materialPath);
    std::wstring source;
    if (!file || !file->ReadLine(source))
    {
      Log(LogMessageType::Error, "Cannot read OpenGL material ", m_materialPath);
      return;
    }
    fragment = source;
    std::wstring texture;
    if (file->ReadLine(texture))
      texturePath = texture;
    if (texturePath.empty())
      fragment.replace_extension(".gl.frag");
    else
      fragment.replace_extension(m_bindless ? ".bindless.gl.frag" : ".array.gl.frag");
  }

  Program candidate(m_gl);
  if (!candidate.AttachShader("RenderPluginGLData/Shaders/Cube.vert").AttachShader(fragment).Link())
    return;

  m_program = std::move(candidate);

  if (texturePath != m_texturePath)
    m_textureId.reset();
  m_texturePath = std::move(texturePath);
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
    const auto * asset = GetAssetsRegistry().GetAsset(m_texturePath);
    if (asset)
      m_textureId = m_palette->GetTextureId(asset->GetUUID());
    if (!m_textureId)
    {
      auto * textureCache = GetAssetCacheRegistry().Get<Assets::TextureAssetCache>();
      const auto image = asset && textureCache
                           ? textureCache->Load<Assets::TextureAsset>(asset)
                           : Assets::TextureAsset::Read(m_texturePath);
      if (!image)
        return false;
      const Render::TexturePalette::TextureData data{image->Width(), image->Height(),
                                                    image->Pixels()};
      m_textureId = asset ? m_palette->UploadTexture(asset->GetUUID(), data)
                          : m_palette->UploadTexture(m_texturePath, data);
    }
  }
  if (!m_textureId || !m_palette->BindToPipeline(*this, {"uPalette", 0, m_textureId}))
    return false;
  if (!m_bindless)
    m_gl.Uniform1ui(m_textureUniform, static_cast<GLuint>(*m_textureId));
  return true;
}

bool CubePipeline::Draw(const Render::Cube & cube, const Mat4f & view, const Mat4f & projection)
{
  if (!m_program || (!m_texturePath.empty() && !BindTexture()))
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
