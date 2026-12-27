#pragma once

#include <filesystem>
#include <memory>
#include <vector>

#include <Assets/Asset.hpp>
#include "OpenGL.h"

namespace Assets
{
class GLSLShader;
}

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

  /// Queues a cached source for the next Link call. Invalid attachments fail that link.
  Program & AttachShader(const GameFramework::Asset & shader);
  /// Transitional path entry point for pipelines awaiting migration.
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
  /// Holds the loaded source and its diagnostic path until linking consumes the queue.
  struct ShaderSource
  {
    std::filesystem::path path;
    std::shared_ptr<Assets::GLSLShader> shader;
  };

  /// @brief Deletes the linked handle and clears its ID.
  void Release() noexcept;

  GLuint m_id = 0;
  std::vector<ShaderSource> m_sources;
};
} // namespace RenderPluginGL
