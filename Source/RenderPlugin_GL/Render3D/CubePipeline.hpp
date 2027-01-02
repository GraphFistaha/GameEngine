#pragma once

#include <map>
#include <memory>

#include <Assets/Asset.hpp>
#include <Game/Math.hpp>
#include <MaterialGroup.hpp>
#include <Shaders/Program.h>
#include <Textures/MaterialData.hpp>

namespace RenderPluginGL
{
/// @brief Draws depth-tested cubes with one material program.
class CubePipeline final
{
public:
  /// @brief Links on the current context. Returns null when the shaders cannot link.
  static std::unique_ptr<CubePipeline> Create(const GameFramework::Asset & fragmentShader);
  /// @brief Deletes the program while the owning GL context is current.
  ~CubePipeline();
  CubePipeline(const CubePipeline &) = delete;
  CubePipeline & operator=(const CubePipeline &) = delete;

  /// @brief Binds once for a group of cubes sharing the same camera and program.
  void Bind(const GameFramework::Mat4f & view, const GameFramework::Mat4f & projection);
  /// Allocates one stable geometry group per distinct pair of resident handles.
  MaterialGroup ResolveGroup(const MaterialData & material);
  /// Enumerates the groups sharing this linked program.
  const std::map<MaterialData, MaterialGroup> & GetGroups() const noexcept;
  /// Returns the stable key for untextured submissions.
  MaterialGroup GetMaterialGroup() const noexcept;

  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Takes the linked program and assigns a material group.
  explicit CubePipeline(std::unique_ptr<Program> linkedProgram);

  std::map<MaterialData, MaterialGroup> m_groups;
  std::unique_ptr<Program> m_program;
  GLint m_view = -1;
  GLint m_projection = -1;
};
} // namespace RenderPluginGL
