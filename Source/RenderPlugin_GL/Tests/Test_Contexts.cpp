//=========================================
/// \file Test_Contexts.cpp
/// \brief Exercises the renderer loader with real window contexts on a graphics desktop.
//=========================================
#include <catch2/catch_test_macros.hpp>

#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string_view>

#include <OpenGL.h>
#include <PluginInterfaces/OpenGLContext.hpp>

namespace
{
using namespace GameFramework;
using namespace RenderPluginGL;

TEST_CASE("GLAD follows the active window and recovers after failed activation", "[OpenGL]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  auto * factory = dynamic_cast<IOpenGLWindowFactory *>(loader->GetInstance());
  auto * windows = dynamic_cast<WindowsPlugin *>(loader->GetInstance());
  REQUIRE(factory);
  REQUIRE(windows);

  const OpenGLContextRequirements requirements;
  WindowUPtr first = factory->NewOpenGLWindow(1, "First", 128, 128, requirements);
  WindowUPtr second = factory->NewOpenGLWindow(2, "Second", 128, 128, requirements);
  WindowUPtr plain = windows->NewWindow(3, "No context", 128, 128);
  auto * a = dynamic_cast<IOpenGLContext *>(first.get());
  auto * b = dynamic_cast<IOpenGLContext *>(second.get());
  auto * unavailable = dynamic_cast<IOpenGLContext *>(plain.get());
  REQUIRE(a);
  REQUIRE(b);
  REQUIRE(unavailable);
  std::optional<OpenGL> firstGL(std::in_place, *a);
  REQUIRE(OpenGL::GetActiveOpenGL() == &*firstGL);
  if (const char * driver = std::getenv("GALLIUM_DRIVER"); driver && std::string_view(driver) == "llvmpipe")
  {
    const auto * renderer = reinterpret_cast<const char *>(glGetString(GL_RENDERER));
    REQUIRE(renderer);
    INFO("GL_RENDERER = " << renderer);
    REQUIRE(std::string_view(renderer).starts_with("llvmpipe"));
  }
  {
    OpenGL secondGL(*b);
    REQUIRE(OpenGL::GetActiveOpenGL() == &secondGL);
    REQUIRE(glClear != nullptr);
    if (glDebugMessageCallback)
    {
      CHECK(glIsEnabled(GL_DEBUG_OUTPUT) == GL_TRUE);
    }

    // Only the second table is modified. Reloading it would lose this marker.
    glClear = nullptr;
    REQUIRE(secondGL.Activate());
    CHECK(glClear == nullptr);
    REQUIRE(firstGL->Activate());
    REQUIRE(glClear != nullptr);
    glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
    REQUIRE(secondGL.Activate());
    CHECK(glClear == nullptr);
    glClearColor(0.0f, 1.0f, 0.0f, 1.0f);
    REQUIRE(firstGL->Activate());
    GLfloat color[4]{};
    glGetFloatv(GL_COLOR_CLEAR_VALUE, color);
    CHECK(color[0] == 1.0f);
    CHECK(color[1] == 0.0f);

    CHECK_THROWS_AS(OpenGL{*unavailable}, std::runtime_error);
    CHECK(OpenGL::GetActiveOpenGL() == nullptr);
    REQUIRE(secondGL.Activate());
    firstGL.reset();
    first.reset();
    REQUIRE(OpenGL::GetActiveOpenGL() == &secondGL);
    CHECK(glClear == nullptr);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, color);
    CHECK(color[1] == 1.0f);

    first = factory->NewOpenGLWindow(1, "Replacement", 128, 128, requirements);
    a = dynamic_cast<IOpenGLContext *>(first.get());
    REQUIRE(a);
    firstGL.emplace(*a);
    REQUIRE(glClear != nullptr);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, color);
    CHECK(color[0] == 0.0f);
    REQUIRE(secondGL.Activate());
  }
  CHECK(OpenGL::GetActiveOpenGL() == nullptr);
  REQUIRE(firstGL->Activate());
  firstGL.reset();
  CHECK(OpenGL::GetActiveOpenGL() == nullptr);
}
} // namespace
