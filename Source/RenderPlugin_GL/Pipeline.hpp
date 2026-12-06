#pragma once

#include <chrono>
#include <optional>
#include <span>

#include <Render/Color.hpp>
#include <Render/Primitive2d/Rect2d.hpp>
#include <Render/Primitive3d/Cube.hpp>

#include "Program.hpp"

namespace RenderPluginGL
{
/// @brief Owns one program and VAO on the scene's current GL context.
class Pipeline
{
public:
  Pipeline(const Pipeline &) = delete;
  Pipeline & operator=(const Pipeline &) = delete;
  void Invalidate() noexcept;
  void Abandon() noexcept;

protected:
  Pipeline(const GladGLContext & gl, const char * vertexShader, const char * fragmentShader,
           std::filesystem::path material = {});
  virtual ~Pipeline();

  bool Bind();
  const GladGLContext & GL() const noexcept { return m_gl; }

private:
  struct Sources
  {
    std::filesystem::path fragmentPath;
    std::optional<std::string> vertex;
    std::optional<std::string> fragment;

    bool operator==(const Sources &) const = default;
  };

  void Reload();
  virtual void UpdateUniforms(const Program & program) noexcept = 0;

  const GladGLContext & m_gl;
  const std::filesystem::path m_vertexPath;
  const std::filesystem::path m_fragmentPath;
  const std::filesystem::path m_materialPath;
  Program m_program;
  GLuint m_vao = 0;
  bool m_invalidated = true;
  std::chrono::steady_clock::time_point m_nextReload{};
  std::optional<Sources> m_lastSources;
};

class BackgroundPipeline final : public Pipeline
{
public:
  explicit BackgroundPipeline(const GladGLContext & gl);
  void Draw(const GameFramework::Render::Color3f & color);

private:
  void UpdateUniforms(const Program & program) noexcept override;
  GLint m_color = -1;
};

class Rect2DPipeline final : public Pipeline
{
public:
  explicit Rect2DPipeline(const GladGLContext & gl);
  void Draw(std::span<const GameFramework::Render::Rect2d> rectangles);

private:
  void UpdateUniforms(const Program & program) noexcept override;
  GLint m_rect = -1;
};

class CubePipeline final : public Pipeline
{
public:
  explicit CubePipeline(const GladGLContext & gl, std::filesystem::path material = {});
  bool Draw(const GameFramework::Render::Cube & cube, const GameFramework::Mat4f & view,
            const GameFramework::Mat4f & projection);

private:
  void UpdateUniforms(const Program & program) noexcept override;
  GLint m_model = -1;
  GLint m_view = -1;
  GLint m_projection = -1;
};
} // namespace RenderPluginGL
