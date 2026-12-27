#pragma once

#include <Assets_def.h>

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

#include <Assets/Asset.hpp>

namespace Assets
{
/// Identifies the pipeline stage declared by a shader file extension.
enum class ShaderStage
{
  Vertex,
  Fragment,
  Geometry
};

/// Owns GLSL text that can be compiled independently on multiple devices.
class ASSETS_API GLSLShader final : public GameFramework::IAssetData
{
public:
  /// Reads a virtual source file and returns null for an invalid stage or unreadable text.
  static std::shared_ptr<GLSLShader> ReadText(const std::filesystem::path & path);

  /// Returns the stage inferred when loading the source.
  ShaderStage GetStage() const noexcept;
  /// Borrows the source for the lifetime of this shader.
  std::string_view GetSource() const & noexcept;
  /// Prevents borrowing from a temporary shader.
  std::string_view GetSource() const && = delete;

private:
  /// Takes ownership of validated source text.
  GLSLShader(ShaderStage stage, std::string source);

  const ShaderStage m_stage;
  const std::string m_source;
};
} // namespace Assets
