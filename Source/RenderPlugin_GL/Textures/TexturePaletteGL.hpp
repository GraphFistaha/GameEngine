#pragma once

#include <map>

#include <Assets/MaterialAsset.hpp>
#include <glad/gl.h>
#include <Render/Internal/TexturePalette.hpp>

namespace RenderPluginGL
{
/// @brief Supplies per-material samplers to a palette on its owning GL context.
class TexturePaletteGL : public GameFramework::Render::TexturePalette
{
public:
  using Sampler = Assets::MaterialAsset::Sampler;

  /// @brief Deletes samplers after the derived palette releases its texture bindings.
  ~TexturePaletteGL() override;

  /// @brief Binds an uploaded texture with the material's sampler settings.
  virtual bool BindSampled(GameFramework::Render::RenderPipeline & pipeline, Binding binding,
                           const GameFramework::Uuid & asset, const Sampler & settings) = 0;

protected:
  /// @brief Associates the sampler cache with the palette's context lifetime.
  TexturePaletteGL(const GladGLContext & gl, const bool & contextAlive) noexcept;
  /// @brief Returns a sampler configured on the current context, or zero on failure.
  GLuint GetSampler(const Sampler & settings);

private:
  const GladGLContext & m_samplerGL;
  const bool & m_samplerContextAlive;
  std::map<Sampler, GLuint> m_samplers;
};
} // namespace RenderPluginGL
