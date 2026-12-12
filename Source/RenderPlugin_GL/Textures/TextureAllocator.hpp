#pragma once

#include <glad/gl.h>

namespace RenderPluginGL
{
/// @brief Describes the storage and sampler state of a 2D or 2D-array texture.
struct TextureParams
{
  GLenum target = GL_TEXTURE_2D;
  GLsizei width;
  GLsizei height;
  GLsizei layers = 1;
  GLsizei mipLevels = 1;
  GLint internalFormat = GL_RGBA8;
  GLenum transferFormat = GL_RGBA;
  GLenum transferType = GL_UNSIGNED_BYTE;
  GLint minFilter = GL_LINEAR;
  GLint magFilter = GL_LINEAR;
  GLint wrapS = GL_CLAMP_TO_EDGE;
  GLint wrapT = GL_CLAMP_TO_EDGE;
};

/// @brief Allocates empty levels on an existing texture name with its context current.
/// The caller owns the name and must discard incomplete storage if allocation fails.
bool AllocTexture(const GladGLContext & gl, GLuint texture, const TextureParams & params) noexcept;
} // namespace RenderPluginGL
