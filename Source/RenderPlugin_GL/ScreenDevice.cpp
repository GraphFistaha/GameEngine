#include "ScreenDevice.hpp"

#include <cstdio>
#include <stdexcept>
#include <string>

#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;

#ifndef NDEBUG
void GLAD_API_PTR LogGLMessage(GLenum, GLenum type, GLuint id, GLenum, GLsizei,
                               const char * message, const void *) noexcept
{
  if (type == GL_DEBUG_TYPE_ERROR)
    std::fprintf(stderr, "OpenGL debug error %u: %s\n", id, message);
}

void EnableDebugOutput(const GladGLContext & gl, int version)
{
  if (gl.DebugMessageCallback && (version >= GLAD_MAKE_VERSION(4, 3) || gl.KHR_debug))
  {
    gl.Enable(GL_DEBUG_OUTPUT);
    gl.DebugMessageCallback(LogGLMessage, nullptr);
  }
}
#endif

IOpenGLContext & ActivateContext(IWindow & window)
{
  auto * context = dynamic_cast<IOpenGLContext *>(&window);
  if (!context || !context->MakeCurrent())
    throw std::runtime_error("Cannot activate OpenGL context for window " +
                             std::to_string(window.GetId()));
  return *context;
}

/// @brief Loads the dispatch table while the owning window's GL context is current.
GladGLContext LoadContext(IOpenGLContext & context, int windowId)
{
  GladGLContext gl{};
  const auto resolve = [](void * user, const char * name) -> GLADapiproc
  {
    return static_cast<IOpenGLContext *>(user)->GetProcAddress(name);
  };
  const int version = gladLoadGLContextUserPtr(&gl, resolve, &context);
  if (!version)
    throw std::runtime_error("Cannot load OpenGL functions for window " + std::to_string(windowId));

  GLint profile = 0;
  if (version >= GLAD_MAKE_VERSION(3, 3) && gl.GetIntegerv)
    gl.GetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  if (!(profile & GL_CONTEXT_CORE_PROFILE_BIT))
    throw std::runtime_error("Window " + std::to_string(windowId) + " needs OpenGL 3.3 core");

#ifndef NDEBUG
  EnableDebugOutput(gl, version);
#endif
  return gl;
}

std::filesystem::path MaterialPath(const Asset * material)
{
  return material ? material->GetPath() : std::filesystem::path{};
}
} // namespace

namespace RenderPluginGL
{
struct ScreenDevice::Scene2D final : Render::IRenderableScene2D
{
  explicit Scene2D(ScreenDevice & device) noexcept
    : device(device)
  {
  }

  void SetBackground(const Render::Color3f & color) override { background = color; }

  void AddRect(const Render::Rect2d & rectangle) override
  {
    device.m_rectangles.push_back(rectangle);
  }

  ~Scene2D() override
  {
    if (background)
      device.m_background = background;
  }

  ScreenDevice & device;
  std::optional<Render::Color3f> background;
};

struct ScreenDevice::Scene3D final : Render::IRenderableScene3D
{
  explicit Scene3D(ScreenDevice & device) noexcept
    : device(device)
  {
  }

  void AddCube(const Render::Cube & cube) override { device.m_cubes.push_back(cube); }

  void SetCamera(const Render::Camera & camera) override { device.m_camera = camera; }

  ScreenDevice & device;
};

ScreenDevice::ScreenDevice(IWindow & window)
  : m_window(window)
  , m_context(ActivateContext(window))
  , m_gl(LoadContext(m_context, window.GetId()))
  , m_programs(m_gl)
{
  m_gl.GenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for window " + std::to_string(GetOwnerId()));
}

ScreenDevice::~ScreenDevice()
{
  const bool contextCurrent = m_context.MakeCurrent();
  if (contextCurrent)
  {
    m_gl.UseProgram(0);
    m_gl.DeleteVertexArrays(1, &m_vao);
  }
  m_programs.Release(contextCurrent);
}

Render::Scene2DUPtr ScreenDevice::AcquireScene2D()
{
  if (!m_frameActive)
    return {};
  return std::make_unique<Scene2D>(*this);
}

Render::Scene3DUPtr ScreenDevice::AcquireScene3D()
{
  if (!m_frameActive)
    return {};
  return std::make_unique<Scene3D>(*this);
}

int ScreenDevice::GetOwnerId() const noexcept
{
  return m_window.GetId();
}

float ScreenDevice::GetAspectRatio() const noexcept
{
  return m_aspectRatio;
}

const IWindow & ScreenDevice::GetWindow() const & noexcept
{
  return m_window;
}

bool ScreenDevice::BeginFrame()
{
  const auto [width, height] = m_context.GetFramebufferSize();
  if (width <= 0 || height <= 0 || !m_context.MakeCurrent())
    return false;

  m_aspectRatio = static_cast<float>(width) / static_cast<float>(height);
  m_frameActive = true;
  m_programs.ProcessRefresh();
  m_background.reset();
  m_rectangles.clear();
  m_cubes.clear();
  m_camera = {};
  m_gl.Viewport(0, 0, width, height);
  return true;
}

void ScreenDevice::EndFrame()
{
  m_frameActive = false;
  m_gl.ClearColor(0, 0, 0, 1);
  m_gl.Clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  m_gl.BindVertexArray(m_vao);

  m_gl.Disable(GL_DEPTH_TEST);
  if (m_background)
    DrawBackground(*m_background);
  DrawRectangles();

  m_gl.Enable(GL_DEPTH_TEST);
  DrawCubes();

  m_context.SwapBuffers();
}

void ScreenDevice::Refresh()
{
  m_programs.Invalidate();
}

void ScreenDevice::DrawBackground(const Render::Color3f & color)
{
  const auto & program = m_programs.Get(Primitive::Background);
  if (!program.program)
    return;
  program.program->Bind();
  m_gl.Uniform3fv(program.color, 1, color.data());
  m_gl.DrawArrays(GL_TRIANGLES, 0, 3);
}

void ScreenDevice::DrawRectangles()
{
  for (const auto & rect : m_rectangles)
  {
    const auto & program = m_programs.Get(Primitive::Rectangle, MaterialPath(rect.GetMaterial()));
    if (!program.program)
      continue;
    program.program->Bind();
    m_gl.Uniform4f(program.rect, rect.X(), rect.Y(), rect.Width(), rect.Height());
    m_gl.DrawArrays(GL_TRIANGLES, 0, 6);
  }
}

void ScreenDevice::DrawCubes()
{
  const auto view = m_camera.GetViewMatrix();
  auto projection = m_camera.GetProjectionMatrix();
  if (m_camera.HasZeroToOneDepth())
  {
    // Remap the projection's clip depth to the OpenGL 3.3 range.
    for (int column = 0; column < 16; column += 4)
      projection.m[column + 2] = 2.0f * projection.m[column + 2] - projection.m[column + 3];
  }

  for (const auto & cube : m_cubes)
  {
    const auto & program = m_programs.Get(Primitive::Cube, MaterialPath(cube.GetMaterial()));
    if (!program.program)
      continue;
    program.program->Bind();
    m_gl.UniformMatrix4fv(program.model, 1, GL_FALSE, cube.GetTransform().m);
    m_gl.UniformMatrix4fv(program.view, 1, GL_FALSE, view.m);
    m_gl.UniformMatrix4fv(program.projection, 1, GL_FALSE, projection.m);
    m_gl.DrawArrays(GL_TRIANGLES, 0, 36);
  }
}
} // namespace RenderPluginGL
