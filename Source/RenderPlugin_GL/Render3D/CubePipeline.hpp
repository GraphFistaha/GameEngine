#pragma once

#include <Render/Primitive3d/Cube.hpp>

#include "../Program.hpp"

namespace RenderPluginGL
{
/// @brief Draws depth-tested cubes with one material program.
class CubePipeline final
{
public:
  /// @brief Allocates the pipeline's VAO on the current GL context.
  explicit CubePipeline(const GladGLContext & gl, std::filesystem::path material = {});
  /// @brief Deletes the VAO and program while the owning GL context is current.
  ~CubePipeline();
  /// @brief Draws a cube or returns false when no program is available.
  bool Draw(const GameFramework::Render::Cube & cube, const GameFramework::Mat4f & view,
            const GameFramework::Mat4f & projection);

  /// @brief Reloads changed shaders while the owning GL context is current.
  void Invalidate();
  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Loads and links the pipeline shaders and refreshes the uniform locations.
  void InitShaders();

  const GladGLContext & m_gl;
  Program m_program;
  const std::filesystem::path m_materialPath;
  GLuint m_vao = 0;
  GLint m_model = -1;
  GLint m_view = -1;
  GLint m_projection = -1;
};
} // namespace RenderPluginGL
