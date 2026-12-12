#pragma once

#include <array>

#include <glad/gl.h>

namespace RenderPluginGL
{
/// @brief Preserves texture binding and unpack state around client-memory uploads.
class TextureUploadState final
{
public:
  /// @brief Selects tightly packed client memory and saves the previous target binding.
  TextureUploadState(const GladGLContext & gl, GLenum target, GLenum binding) noexcept;
  /// @brief Restores texture and pixel unpack state on the current context.
  ~TextureUploadState();
  /// @brief Prevents duplicate restoration of the saved state.
  TextureUploadState(const TextureUploadState &) = delete;
  /// @brief Prevents overwriting saved state.
  TextureUploadState & operator=(const TextureUploadState &) = delete;

private:
  /// @brief Holds a pixel-store value and the setting needed for the upload.
  struct Setting
  {
    GLenum name;
    GLint upload;
    GLint previous = 0;
  };

  const GladGLContext & m_gl;
  GLenum m_target;
  GLint m_texture = 0;
  GLint m_buffer = 0;
  std::array<Setting, 6> m_settings{{
    {GL_UNPACK_ALIGNMENT, 1},
    {GL_UNPACK_ROW_LENGTH, 0},
    {GL_UNPACK_IMAGE_HEIGHT, 0},
    {GL_UNPACK_SKIP_PIXELS, 0},
    {GL_UNPACK_SKIP_ROWS, 0},
    {GL_UNPACK_SKIP_IMAGES, 0},
  }};
};
} // namespace RenderPluginGL
