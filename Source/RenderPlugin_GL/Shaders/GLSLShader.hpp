//=========================================
/// \file    GLSLShader.hpp
/// \brief   Reads a single GLSL stage through the virtual file system.
//=========================================
#pragma once

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

namespace RenderPluginGL
{
/// Identifies the pipeline stage declared by a shader file extension.
enum class ShaderStage
{
  Vertex,
  Fragment,
  Geometry
};

/// Owns temporary text while an attachment is preprocessed.
class GLSLShader final
{
public:
  /// Reads a virtual source file and returns null for an invalid stage or unreadable text.
  static std::unique_ptr<GLSLShader> ReadText(const std::filesystem::path & path);

  /// Returns the stage inferred when loading the source.
  ShaderStage GetStage() const noexcept;
  /// Borrows the source for the lifetime of this shader.
  std::string_view GetSource() const noexcept;

private:
  /// Takes ownership of validated source text.
  GLSLShader(ShaderStage stage, std::string source);

  const ShaderStage m_stage;
  const std::string m_source;
};
} // namespace RenderPluginGL
