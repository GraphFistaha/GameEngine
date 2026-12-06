#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <glad/gl.h>

namespace RenderPluginGL
{
/// @brief Owns a linked program. GL operations require its context to be current.
class Program
{
public:
  /// @brief Starts an empty program associated with the dispatch table.
  explicit Program(const GladGLContext & gl) noexcept;
  /// @brief Transfers ownership of the linked handle and pending shader sources.
  Program(Program && other) noexcept;
  /// @brief Releases the old handle and takes ownership of the replacement.
  Program & operator=(Program && other) noexcept;
  /// @brief Deletes the linked program while its GL context is current.
  ~Program();

  /// @brief Reads a shader file and queues its source and path for the next link attempt.
  void AttachShader(GLenum stage, const std::filesystem::path & path);
  /// @brief Replaces the handle after a successful link of changed sources and reports whether it changed.
  bool Link();
  /// @brief Reports whether the object owns a linked program.
  explicit operator bool() const noexcept { return m_id != 0; }
  /// @brief Makes the linked program current on the owning context.
  void Bind() const noexcept;
  /// @brief Looks up a uniform location in the currently linked program.
  GLint UniformLocation(const char * name) const noexcept;
  /// @brief Drops the handle when its GL context is unavailable.
  void Abandon() noexcept;

private:
  struct ShaderSource
  {
    GLenum stage;
    std::filesystem::path path;
    std::optional<std::string> text;

    /// @brief Compares the stage, file path, and source against a previous link attempt.
    bool operator==(const ShaderSource &) const = default;
  };

  /// @brief Deletes the linked handle and clears its ID.
  void Release() noexcept;

  const GladGLContext * m_gl;
  GLuint m_id = 0;
  std::vector<ShaderSource> m_sources;
  std::vector<ShaderSource> m_lastAttempt;
};
} // namespace RenderPluginGL
