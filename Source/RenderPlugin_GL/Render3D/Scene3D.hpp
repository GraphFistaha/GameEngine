#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <vector>

#include <Render/Internal/TexturePalette.hpp>
#include <Render/Scene3d.hpp>

#include <RenderPlugin_GL/Render3D/CubePipeline.hpp>

namespace RenderPluginGL
{
/// @brief Records 3D submissions and draws each cube using its material pipeline.
class Scene3D
{
public:
  /// @brief Creates the scene and its default pipelines on the current context.
  explicit Scene3D(const GladGLContext & gl);
  /// @brief Returns a game-facing submission handle for the current frame.
  GameFramework::Render::Scene3DUPtr Acquire();
  /// @brief Clears the previous frame's recorded scene data.
  void BeginFrame() noexcept;
  /// @brief Executes the scene's pipelines in draw order with its context current.
  void Draw();
  /// @brief Reloads the scene's pipeline shaders while its GL context is current.
  void Invalidate();
  /// @brief Discards pipeline handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  struct Submission;

  const GladGLContext & m_gl;
  bool m_contextAlive = true;
  bool m_bindless = false;
  std::unique_ptr<GameFramework::Render::TexturePalette> m_texturePalette;
  CubePipeline m_defaultPipeline;
  std::map<std::filesystem::path, CubePipeline> m_materialPipelines;
  GameFramework::Render::Camera m_camera;
  std::vector<GameFramework::Render::Cube> m_cubes;
};
} // namespace RenderPluginGL
