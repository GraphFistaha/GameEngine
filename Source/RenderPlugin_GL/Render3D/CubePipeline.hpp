#pragma once

#include <MaterialGroup.hpp>
#include <filesystem>
#include <memory>

#include <Game/Math.hpp>

#include "../Program.hpp"

namespace RenderPluginGL
{
/// @brief Draws depth-tested cubes with one material program.
class CubePipeline final
{
public:
  /// @brief Links on the current context. Returns null when the shaders cannot link.
  static std::unique_ptr<CubePipeline> Create(const std::filesystem::path & fragmentShader);
  /// @brief Deletes the VAO and program while the owning GL context is current.
  ~CubePipeline();
  /// Returns the immutable batching key.
  MaterialGroup GetMaterialGroup() const noexcept;
  CubePipeline(const CubePipeline &) = delete;
  CubePipeline & operator=(const CubePipeline &) = delete;

  /// @brief Binds once for a group of cubes sharing the same camera and program.
  void Bind(const GameFramework::Mat4f & view, const GameFramework::Mat4f & projection);
  /// @brief Draws one cube while this pipeline is bound.
  void Draw(const GameFramework::Mat4f & transform);

  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Takes the linked program and acquires its device-local VAO.
  explicit CubePipeline(std::unique_ptr<Program> linkedProgram);

  const MaterialGroup m_materialGroup;
  std::unique_ptr<Program> m_program;
  GLuint m_vao = 0;
  GLint m_model = -1;
  GLint m_view = -1;
  GLint m_projection = -1;
};
} // namespace RenderPluginGL
