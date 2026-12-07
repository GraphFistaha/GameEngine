#include "TextureAllocator.hpp"

#include <algorithm>
#include <bit>

#include <RenderPlugin_GL/Textures/TextureUploadState.hpp>

namespace RenderPluginGL
{
bool AllocTexture(const GladGLContext & gl, GLuint texture, const TextureParams & params) noexcept
{
  const bool array = params.target == GL_TEXTURE_2D_ARRAY;
  if (!texture || (!array && params.target != GL_TEXTURE_2D) || params.width <= 0 ||
      params.height <= 0 || params.layers <= 0 || (!array && params.layers != 1) ||
      params.mipLevels <= 0 ||
      params.mipLevels >
        std::bit_width(static_cast<unsigned>(std::max(params.width, params.height))) ||
      gl.GetError() != GL_NO_ERROR)
    return false;

  const TextureUploadState state(gl, params.target,
                                 array ? GL_TEXTURE_BINDING_2D_ARRAY : GL_TEXTURE_BINDING_2D);
  gl.BindTexture(params.target, texture);
  if (gl.GetError() != GL_NO_ERROR)
    return false;

  gl.TexParameteri(params.target, GL_TEXTURE_BASE_LEVEL, 0);
  gl.TexParameteri(params.target, GL_TEXTURE_MAX_LEVEL, params.mipLevels - 1);
  gl.TexParameteri(params.target, GL_TEXTURE_MIN_FILTER, params.minFilter);
  gl.TexParameteri(params.target, GL_TEXTURE_MAG_FILTER, params.magFilter);
  gl.TexParameteri(params.target, GL_TEXTURE_WRAP_S, params.wrapS);
  gl.TexParameteri(params.target, GL_TEXTURE_WRAP_T, params.wrapT);
  if (gl.GetError() != GL_NO_ERROR)
    return false;

  for (GLint level = 0; level < params.mipLevels; ++level)
  {
    const auto width = std::max(1, params.width >> level);
    const auto height = std::max(1, params.height >> level);
    if (array)
      gl.TexImage3D(params.target, level, params.internalFormat, width, height, params.layers, 0,
                    params.transferFormat, params.transferType, nullptr);
    else
      gl.TexImage2D(params.target, level, params.internalFormat, width, height, 0,
                    params.transferFormat, params.transferType, nullptr);
    if (gl.GetError() != GL_NO_ERROR)
      return false;
  }
  return true;
}
} // namespace RenderPluginGL
