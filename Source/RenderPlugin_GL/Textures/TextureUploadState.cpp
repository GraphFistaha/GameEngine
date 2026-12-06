#include "TextureUploadState.hpp"

namespace RenderPluginGL
{
TextureUploadState::TextureUploadState(const GladGLContext & gl, GLenum target,
                                       GLenum binding) noexcept
  : m_gl(gl)
  , m_target(target)
{
  gl.GetIntegerv(binding, &m_texture);
  gl.GetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &m_buffer);
  gl.BindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
  for (auto & setting : m_settings)
  {
    gl.GetIntegerv(setting.name, &setting.previous);
    gl.PixelStorei(setting.name, setting.upload);
  }
}

TextureUploadState::~TextureUploadState()
{
  m_gl.BindTexture(m_target, static_cast<GLuint>(m_texture));
  m_gl.BindBuffer(GL_PIXEL_UNPACK_BUFFER, static_cast<GLuint>(m_buffer));
  for (const auto & setting : m_settings)
    m_gl.PixelStorei(setting.name, setting.previous);
}
} // namespace RenderPluginGL
