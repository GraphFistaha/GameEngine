#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <vector>

#include <Render/Scene3d.hpp>

#include "CubePipeline.hpp"

namespace RenderPluginGL
{
/// @brief Records 3D submissions and draws each cube using its material pipeline.
class Scene3D
{
public:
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

  /// @brief One opaque cube borrowing a device pipeline for the current frame.
  struct CubeDrawCommand
  {
    CubePipeline * pipeline;
    GameFramework::Mat4f transform;
  };

  /// @brief Resolves the program on the current context and records a drawable cube.
  void SubmitCube(const GameFramework::Render::Cube & cube);
  /// @brief Returns a custom or fallback pipeline, or null if neither is available.
  CubePipeline * ResolvePipeline(const GameFramework::Asset * material);

  std::unique_ptr<CubePipeline> m_defaultPipeline =
    CubePipeline::Create("RenderPluginGLData/Shaders/Fallback.frag");
  std::map<std::filesystem::path, std::unique_ptr<CubePipeline>> m_cubePipelines;
  GameFramework::Render::Camera m_camera;
  std::vector<CubeDrawCommand> m_drawCommands;
};
} // namespace RenderPluginGL
