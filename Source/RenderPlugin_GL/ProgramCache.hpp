#pragma once

#include <chrono>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>

#include "Program.hpp"

namespace RenderPluginGL
{
enum class Primitive
{
  Background,
  Rectangle,
  Cube,
};

struct CachedProgram
{
  std::unique_ptr<Program> program;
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
  explicit ProgramCache(const GladGLContext & gl) noexcept;
  const CachedProgram & Get(Primitive primitive, const std::filesystem::path & material = {});
  void Invalidate() noexcept;
  void ProcessRefresh() noexcept;
  void Release(bool contextCurrent) noexcept;

private:
  struct Entry
  {
    CachedProgram program;
    std::optional<std::string> lastVertexSource;
    std::optional<std::string> lastFragmentSource;
    std::filesystem::path lastFragmentPath;
    bool dirty = true;
  };

  const CachedProgram & GetBuiltin(Primitive primitive, const std::filesystem::path & fragment);
  void Update(Entry & entry, Primitive primitive, const std::filesystem::path & fragment);

  const GladGLContext & m_gl;
  std::chrono::steady_clock::time_point m_nextRefresh{};
  bool m_refreshRequested = false;
  std::map<std::pair<Primitive, std::filesystem::path>, Entry> m_builtins;
  std::map<std::pair<Primitive, std::filesystem::path>, Entry> m_materials;
};
} // namespace RenderPluginGL
