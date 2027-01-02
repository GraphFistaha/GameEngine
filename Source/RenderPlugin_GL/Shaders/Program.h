//=========================================
/// \file Program.h
/// \brief OpenGL program assembly and lifetime.
//=========================================
#pragma once

#include <filesystem>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <Assets/Asset.hpp>
#include <OpenGL.h>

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

  /// Assembles a stage with optional macro names for the next Link call. Invalid attachments fail that link.
  Program & AttachShader(const GameFramework::Asset & shader,
                         std::initializer_list<std::string_view> compileArgs = {});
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
    std::string source;
  };

  /// @brief Deletes the linked handle and clears its ID.
  void Release() noexcept;

  GLuint m_id = 0;
  std::vector<ShaderSource> m_sources;
};
} // namespace RenderPluginGL
