#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "OpenGL.h"

namespace RenderPluginGL
{
/// @brief Owns a linked program. GL operations require its context to be current.
class Program
{
public:
  /// @brief Starts an empty program.
  Program() = default;
  Program(const Program &) = delete;
  Program & operator=(const Program &) = delete;
  /// @brief Deletes the linked program while its GL context is current.
  ~Program();

  /// @brief Queues a shader file for linking and returns this builder for chaining.
  Program & AttachShader(const std::filesystem::path & path);
  /// @brief Consumes the queued shader sources and creates a linked program.
  bool Link();
  /// @brief Reports whether the object owns a linked program.
  explicit operator bool() const noexcept;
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
  };

  /// @brief Deletes the linked handle and clears its ID.
  void Release() noexcept;

  GLuint m_id = 0;
  std::vector<ShaderSource> m_sources;
};
} // namespace RenderPluginGL
