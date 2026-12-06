#pragma once

#include <chrono>
#include <filesystem>
#include <optional>
#include <string>

namespace RenderPluginGL
{
class Program;

/// @brief Tracks shader source changes and coalesces invalidation requests.
class ShaderReload
{
public:
  /// @brief Records the built-in shader paths and optional material override.
  ShaderReload(const char * vertexShader, const char * fragmentShader,
               std::filesystem::path material = {});
  /// @brief Requests a source check on the next eligible draw.
  void Invalidate() noexcept;
  /// @brief Queues changed sources on the supplied program for the pipeline to link.
  bool AttachChangedShaders(Program & program);

private:
  struct Sources
  {
    std::filesystem::path fragmentPath;
    std::optional<std::string> vertex;
    std::optional<std::string> fragment;

    /// @brief Detects whether the resolved shader path or source text changed.
    bool operator==(const Sources &) const = default;
  };

  const std::filesystem::path m_vertexPath;
  const std::filesystem::path m_fragmentPath;
  const std::filesystem::path m_materialPath;
  bool m_invalidated = true;
  std::chrono::steady_clock::time_point m_nextReload{};
  std::optional<Sources> m_lastSources;
};
} // namespace RenderPluginGL
