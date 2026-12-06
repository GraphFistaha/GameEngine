#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <Render/Internal/RenderPipeline.hpp>
#include <glad/gl.h>

namespace RenderPluginGL
{
/// @brief Owns a linked program. GL operations require its context to be current.
class Program : public GameFramework::Render::RenderPipeline
{
public:
  /// @brief Starts an empty program associated with the dispatch table.
  explicit Program(const GladGLContext & gl) noexcept;
  /// @brief Transfers ownership of the linked handle and pending shader sources.
  Program(Program && other) noexcept;
  /// @brief Releases the old handle and takes ownership of the replacement.
  Program & operator=(Program && other) noexcept;
  /// @brief Deletes the linked program while its GL context is current.
  ~Program() override;

  /// @brief Queues a shader file for linking and returns this builder for chaining.
  Program & AttachShader(const std::filesystem::path & path);
  /// @brief Consumes the queued shader sources and creates a linked program.
  bool Link();
  /// @brief Reports whether the object owns a linked program.
  explicit operator bool() const noexcept { return m_id != 0; }
  /// @brief Makes the linked program current on the owning context.
  void Bind() const noexcept;
  /// @brief Looks up a uniform location in the currently linked program.
  GLint UniformLocation(const char * name) const noexcept;
  /// @brief Drops the handle when its GL context is unavailable.
  void Abandon() noexcept;
  /// @brief Returns the owning GL dispatch table for pipeline compatibility checks.
  const GladGLContext & Context() const noexcept { return *m_gl; }

private:
  struct ShaderSource
  {
    GLenum stage;
    std::filesystem::path path;
    std::optional<std::string> text;
  };

  /// @brief Deletes the linked handle and clears its ID.
  void Release() noexcept;

  const GladGLContext * m_gl;
  GLuint m_id = 0;
  std::vector<ShaderSource> m_sources;
};
} // namespace RenderPluginGL
