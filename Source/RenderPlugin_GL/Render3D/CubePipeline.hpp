#pragma once

#include <Render/Primitive3d/Cube.hpp>

#include "../Program.hpp"
#include "../ShaderReload.hpp"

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

  /// @brief Schedules a shader source check before a later draw.
  void Invalidate() noexcept { m_shaders.Invalidate(); }
  /// @brief Drops the GL handles when the owning context is unavailable.
  void Abandon() noexcept;

private:
  /// @brief Refreshes uniform locations after successful program relinking.
  void UpdateUniforms() noexcept;

  const GladGLContext & m_gl;
  Program m_program;
  ShaderReload m_shaders;
  GLuint m_vao = 0;
  GLint m_model = -1;
  GLint m_view = -1;
  GLint m_projection = -1;
};
} // namespace RenderPluginGL
