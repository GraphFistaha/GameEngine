#pragma once

#include <filesystem>
#include <map>
#include <vector>

#include <Render/Scene3d.hpp>

#include "Pipeline.hpp"

namespace RenderPluginGL
{
/// @brief Records 3D submissions and draws each cube using its material pipeline.
class Scene3D
{
public:
  explicit Scene3D(const GladGLContext & gl);
  GameFramework::Render::Scene3DUPtr Acquire();
  void BeginFrame() noexcept;
  void Draw();
  void Invalidate() noexcept;
  void Abandon() noexcept;

private:
  struct Submission;

  const GladGLContext & m_gl;
  CubePipeline m_defaultPipeline;
  std::map<std::filesystem::path, CubePipeline> m_materialPipelines;
  GameFramework::Render::Camera m_camera;
  std::vector<GameFramework::Render::Cube> m_cubes;
};
} // namespace RenderPluginGL
