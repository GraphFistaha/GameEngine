#pragma once

#include <chrono>
#include <filesystem>
#include <map>
#include <optional>
#include <string>

#include "GLFunctions.hpp"

namespace RenderPluginGL
{
enum class Primitive
{
  Background,
  Rectangle,
  Cube,
};

struct Program
{
  GLuint id = 0;
  GLint color = -1;
  GLint rect = -1;
  GLint model = -1;
  GLint view = -1;
  GLint projection = -1;
};

/// @brief Owns linked programs for one screen device context.
class ProgramCache
{
public:
  explicit ProgramCache(const GLFunctions & gl) noexcept;
  const Program & Get(Primitive primitive, const std::filesystem::path & material = {});
  void Invalidate() noexcept;
  void ProcessRefresh() noexcept;
  void Release() noexcept;

private:
  struct Entry
  {
    Program program;
    std::optional<std::string> lastVertexSource;
    std::optional<std::string> lastFragmentSource;
    std::filesystem::path lastFragmentPath;
    bool dirty = true;
  };

  const Program & GetBuiltin(Primitive primitive, const std::filesystem::path & fragment);
  void Update(Entry & entry, Primitive primitive, const std::filesystem::path & fragment);

  const GLFunctions & m_gl;
  std::chrono::steady_clock::time_point m_nextRefresh{};
  bool m_refreshRequested = false;
  std::map<std::pair<Primitive, std::filesystem::path>, Entry> m_builtins;
  std::map<std::pair<Primitive, std::filesystem::path>, Entry> m_materials;
};
} // namespace RenderPluginGL
