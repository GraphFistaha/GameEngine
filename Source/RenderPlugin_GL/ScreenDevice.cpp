#include "ScreenDevice.hpp"

#include <cstdio>
#include <string>
#include <string_view>

#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;

#ifndef NDEBUG
void APIENTRY LogGLMessage(GLenum, GLenum type, GLuint id, GLenum, GLsizei, const char * message,
                           const void *) noexcept
{
  constexpr GLenum errorMessage = 0x824C;
  if (type == errorMessage)
    std::fprintf(stderr, "OpenGL debug error %u: %s\n", id, message);
}

void EnableDebugOutput(const IOpenGLContext & context, GLint major, GLint minor)
{
  constexpr GLenum numExtensions = 0x821D;
  constexpr GLenum debugOutput = 0x92E0;
  using GetStringIndexed = const GLubyte *(APIENTRY *)(GLenum, GLuint);
  using SetDebugCallback = void(APIENTRY *)(decltype(&LogGLMessage), const void *);
  const auto setCallback =
    reinterpret_cast<SetDebugCallback>(context.GetProcAddress("glDebugMessageCallback"));
  const auto getString = reinterpret_cast<GetStringIndexed>(context.GetProcAddress("glGetStringi"));
  if (!setCallback || !getString)
    return;

  bool supported = major > 4 || (major == 4 && minor >= 3);
  GLint count = 0;
  glGetIntegerv(numExtensions, &count);
  for (GLint i = 0; i < count && !supported; ++i)
  {
    const auto * name = reinterpret_cast<const char *>(getString(GL_EXTENSIONS, i));
    supported = name && std::string_view(name) == "GL_KHR_debug";
  }
  if (supported)
  {
    glEnable(debugOutput);
    setCallback(LogGLMessage, nullptr);
  }
}
#endif

IOpenGLContext & ActivateContext(IWindow & window)
{
  const auto windowId = std::to_string(window.GetId());
  auto * context = dynamic_cast<IOpenGLContext *>(&window);
  if (!context || !context->MakeCurrent())
    throw std::runtime_error("Cannot activate OpenGL context for window " + windowId);

  GLint major = 0;
  GLint minor = 0;
  glGetIntegerv(RenderPluginGL::MajorVersion, &major);
  glGetIntegerv(RenderPluginGL::MinorVersion, &minor);
  GLint profile = 0;
  if (major > 3 || (major == 3 && minor >= 3))
    glGetIntegerv(RenderPluginGL::ContextProfileMask, &profile);
  if (!(profile & RenderPluginGL::CoreProfileBit))
    throw std::runtime_error("Window " + windowId + " needs OpenGL 3.3 core");

#ifndef NDEBUG
  EnableDebugOutput(*context, major, minor);
#endif
  return *context;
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
  , m_gl(m_context)
  , m_programs(m_gl)
{
  m_gl.GenVertexArrays(1, &m_vao);
  if (!m_vao)
    throw std::runtime_error("Cannot create OpenGL VAO for window " + std::to_string(GetOwnerId()));
}

ScreenDevice::~ScreenDevice()
{
  if (m_context.MakeCurrent())
  {
    m_gl.UseProgram(0);
    m_programs.Release();
    m_gl.DeleteVertexArrays(1, &m_vao);
  }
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
  glViewport(0, 0, width, height);
  return true;
}

void ScreenDevice::EndFrame()
{
  m_frameActive = false;
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  m_gl.BindVertexArray(m_vao);

  glDisable(GL_DEPTH_TEST);
  if (m_background)
    DrawBackground(*m_background);
  DrawRectangles();

  glEnable(GL_DEPTH_TEST);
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
  if (!program.id)
    return;
  m_gl.UseProgram(program.id);
  m_gl.Uniform3fv(program.color, 1, color.data());
  glDrawArrays(GL_TRIANGLES, 0, 3);
}

void ScreenDevice::DrawRectangles()
{
  for (const auto & rect : m_rectangles)
  {
    const auto & program = m_programs.Get(Primitive::Rectangle, MaterialPath(rect.GetMaterial()));
    if (!program.id)
      continue;
    m_gl.UseProgram(program.id);
    m_gl.Uniform4f(program.rect, rect.X(), rect.Y(), rect.Width(), rect.Height());
    glDrawArrays(GL_TRIANGLES, 0, 6);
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
    if (!program.id)
      continue;
    m_gl.UseProgram(program.id);
    m_gl.UniformMatrix4fv(program.model, 1, GL_FALSE, cube.GetTransform().m);
    m_gl.UniformMatrix4fv(program.view, 1, GL_FALSE, view.m);
    m_gl.UniformMatrix4fv(program.projection, 1, GL_FALSE, projection.m);
    glDrawArrays(GL_TRIANGLES, 0, 36);
  }
}
} // namespace RenderPluginGL
