#pragma once

#include <memory>

#include <glad/gl.h>
#include <Render/Internal/TexturePalette.hpp>

namespace RenderPluginGL
{
class Program;

/// @brief Holds the selected shader layout alongside the context-local palette.
struct TexturePaletteSelection
{
  std::unique_ptr<GameFramework::Render::TexturePalette> palette;
  bool bindless;
};

/// @brief Selects a palette. The context flag must outlive it and is false on context loss.
TexturePaletteSelection CreateTexturePalette(const GladGLContext & gl, const bool & contextAlive);

/// @brief Identifies a linked GL program belonging to the palette's context.
const Program * GetPaletteProgram(GameFramework::Render::RenderPipeline & pipeline,
                                  const GladGLContext & gl) noexcept;
/// @brief Validates input dimensions and tightly packed RGBA8 bytes against the GL limit.
bool IsValidTexture(GameFramework::Render::TexturePalette::TextureData data,
                    unsigned maxSize) noexcept;
/// @brief Sets base-level filtering and clamping before a texture is used.
void SetPaletteTextureParameters(const GladGLContext & gl, GLenum target) noexcept;
} // namespace RenderPluginGL
