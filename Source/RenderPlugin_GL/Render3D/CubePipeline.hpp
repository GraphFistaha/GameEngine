#pragma once

#include <filesystem>
#include <memory>

#include <Assets/Asset.hpp>
#include <Game/Math.hpp>

#include <Program.hpp>
#include <MaterialGroup.hpp>

namespace RenderPluginGL
{
/// @brief Draws depth-tested cubes with one material program.
class CubePipeline final
{
public:
  /// @brief Links on the current context. Returns null when the shaders cannot link.
  static std::unique_ptr<CubePipeline> Create(const GameFramework::Asset & fragmentShader);
  /// Transitional entry point for path-based tests.
  static std::unique_ptr<CubePipeline> Create(const std::filesystem::path & path)
  {
    return Create(GameFramework::Asset(GameFramework::AssetType::ShaderSource,
                                       GameFramework::Uuid::MakeRandomUuid(), path));
  }
  /// @brief Deletes the program while the owning GL context is current.
  ~CubePipeline();
  CubePipeline(const CubePipeline &) = delete;
  CubePipeline & operator=(const CubePipeline &) = delete;

  /// @brief Binds once for a group of cubes sharing the same camera and program.
  void Bind(const GameFramework::Mat4f & view, const GameFramework::Mat4f & projection);
  /// Returns this pipeline's immutable batching key.
  MaterialGroup GetMaterialGroup() const noexcept;

  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Takes the linked program and assigns a material group.
  explicit CubePipeline(std::unique_ptr<Program> linkedProgram);

  const MaterialGroup m_materialGroup;
  std::unique_ptr<Program> m_program;
  GLint m_view = -1;
  GLint m_projection = -1;
};
} // namespace RenderPluginGL
