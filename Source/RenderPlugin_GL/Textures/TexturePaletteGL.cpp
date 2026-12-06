#include "TexturePaletteGL.hpp"

#include <cstdlib>
#include <string_view>

#include "../Program.hpp"
#include "ArrayTexturePalette.hpp"
#include "BindlessTexturePalette.hpp"

namespace RenderPluginGL
{
TexturePaletteSelection CreateTexturePalette(const GladGLContext & gl, const bool & contextAlive)
{
  const auto * mode = std::getenv("GAMEENGINE_GL_TEXTURE_PALETTE");
  const bool forceArray = mode && std::string_view(mode) == "array";
  if (!forceArray && BindlessTexturePalette::IsSupported(gl))
    return {std::make_unique<BindlessTexturePalette>(gl, contextAlive), true};
  return {std::make_unique<ArrayTexturePalette>(gl, contextAlive), false};
}

const Program * GetPaletteProgram(GameFramework::Render::RenderPipeline & pipeline,
                                  const GladGLContext & gl) noexcept
{
  const auto * program = dynamic_cast<const Program *>(&pipeline);
  return program && *program && &program->Context() == &gl ? program : nullptr;
}

bool IsValidTexture(GameFramework::Render::TexturePalette::TextureData data,
                    unsigned maxSize) noexcept
{
  return data.width > 0 && data.height > 0 && data.width <= maxSize && data.height <= maxSize &&
         data.rgba.size() == std::uint64_t(data.width) * data.height * 4;
}

void SetPaletteTextureParameters(const GladGLContext & gl, GLenum target) noexcept
{
  gl.TexParameteri(target, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  gl.TexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  gl.TexParameteri(target, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gl.TexParameteri(target, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}
} // namespace RenderPluginGL
