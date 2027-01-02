#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <tuple>
#include <vector>

#include <DrawCallBuffer.hpp>
#include <Render/Scene3d.hpp>
#include <Render3D/CubeGeometryCache/CubeGeometryCache.hpp>
#include <Shaders/BuiltinShaders.hpp>
#include <Textures/TextureCache.hpp>

#include "CubePipeline.hpp"

namespace RenderPluginGL
{
/// @brief Records 3D submissions and draws each cube using its material pipeline.
class Scene3D
{
public:
  /// Selects texture support for this device while its context is active.
  Scene3D();
  /// @brief Returns a game-facing submission handle for the current frame.
  GameFramework::Render::Scene3DUPtr Acquire();
  /// @brief Clears the previous frame's recorded scene data.
  void BeginFrame() noexcept;
  /// @brief Executes the scene's pipelines in draw order with its context current.
  void Draw();
  /// @brief Discards pipeline handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  struct Submission;

  /// Stages one pipeline and remembers its command range.
  void PrepareBatch(CubePipeline * pipeline);

  /// @brief Resolves the program on the current context and records a drawable cube.
  void SubmitCube(const GameFramework::Render::Cube & cube);
  /// @brief Returns a custom or fallback pipeline, or null if neither is available.
  CubePipeline * ResolvePipeline(const GameFramework::Asset * material, MaterialData & resolved);

  TextureCache m_textureCache;
  std::unique_ptr<CubePipeline> m_defaultPipeline =
    CubePipeline::Create(BuiltinShaders::Get(BuiltinShaders::FallbackFragment));
  std::map<std::filesystem::path, std::unique_ptr<CubePipeline>> m_cubePipelines;
  GameFramework::Render::Camera m_camera;
  CubeGeometryCache m_cubeGeometryCache;
  DrawCallBuffer m_drawCallBuffer;
  std::vector<std::tuple<CubePipeline *, uint32_t, GLsizei>> m_batches;
};
} // namespace RenderPluginGL
