#pragma once

#include <chrono>
#include <optional>

#include "Program.hpp"

namespace RenderPluginGL
{
/// @brief Owns one program and VAO on the scene's current GL context.
class PipelineResources
{
public:
  /// @brief Keeps GL handles under unique ownership.
  PipelineResources(const PipelineResources &) = delete;
  /// @brief Prevents copying GL handles between resource owners.
  PipelineResources & operator=(const PipelineResources &) = delete;
  enum class BindResult
  {
    Unavailable,
    Bound,
    Relinked,
  };

  /// @brief Creates a VAO for the pipeline and records its shader paths.
  PipelineResources(const GladGLContext & gl, const char * vertexShader,
                    const char * fragmentShader, std::filesystem::path material = {});
  /// @brief Deletes the VAO and program while their context is current.
  ~PipelineResources();

  /// @brief Marks the shader sources for a check before the next eligible draw.
  void Invalidate() noexcept;
  /// @brief Drops GL handles when the owning context cannot be made current.
  void Abandon() noexcept;
  /// @brief Binds the usable program and VAO and reports whether uniforms must be refreshed.
  BindResult Bind();
  /// @brief Returns the linked program for uniform lookup after a successful bind.
  const Program & GetProgram() const noexcept { return m_program; }
  /// @brief Returns the owning context's dispatch table for draw commands.
  const GladGLContext & GL() const noexcept { return m_gl; }

private:
  struct Sources
  {
    std::filesystem::path fragmentPath;
    std::optional<std::string> vertex;
    std::optional<std::string> fragment;

    /// @brief Detects whether the resolved shader path or source text changed.
    bool operator==(const Sources &) const = default;
  };

  /// @brief Replaces the program only after changed shader sources link successfully.
  bool Reload();

  const GladGLContext & m_gl;
  const std::filesystem::path m_vertexPath;
  const std::filesystem::path m_fragmentPath;
  const std::filesystem::path m_materialPath;
  Program m_program;
  GLuint m_vao = 0;
  bool m_invalidated = true;
  std::chrono::steady_clock::time_point m_nextReload{};
  std::optional<Sources> m_lastSources;
};
} // namespace RenderPluginGL
