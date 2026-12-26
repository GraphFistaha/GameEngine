//=========================================
/// \file Test_Programs.cpp
/// \brief Checks OpenGL program and pipeline lifetimes with stubbed GL calls.
//=========================================
#include <catch2/catch_test_macros.hpp>

#include <Files/FileManager.hpp>
#include <PluginInterfaces/OpenGLContext.hpp>
#include <Program.hpp>
#include <Render3D/CubePipeline.hpp>

namespace
{
using namespace GameFramework;
using namespace RenderPluginGL;

//--------------------------------------------
//
// Creates a real context while the caller keeps the window plugin loaded.
//
//--------------------------------------------
WindowUPtr CreateTestWindow(IPluginLoader & loader)
{
  auto * factory = dynamic_cast<IOpenGLWindowFactory *>(loader.GetInstance());
  REQUIRE(factory);
  WindowUPtr window = factory->NewOpenGLWindow(1, "OpenGL program test", 128, 128, OpenGLContextRequirements{});
  REQUIRE(window);
  return window;
}

GLuint nextProgram = 1;
GLuint nextShader = 1;
GLuint nextVertexArray = 1;
GLuint boundProgram = 0;
GLuint boundVertexArray = 0;
unsigned deletedPrograms = 0;
unsigned deletedShaders = 0;
unsigned deletedVertexArrays = 0;
unsigned linkCalls = 0;
bool compileSuccess = true;
bool linkSuccess = true;

//--------------------------------------------
//
// Installs independent fake handles and status checks for each test run.
//
//--------------------------------------------
void InstallGLStubs()
{
  nextProgram = nextShader = nextVertexArray = 1;
  boundProgram = boundVertexArray = 0;
  deletedPrograms = deletedShaders = deletedVertexArrays = linkCalls = 0;
  compileSuccess = linkSuccess = true;

  glCreateProgram = []() -> GLuint { return nextProgram++; };
  glCreateShader = [](GLenum) -> GLuint { return nextShader++; };
  glDeleteProgram = [](GLuint) { ++deletedPrograms; };
  glDeleteShader = [](GLuint) { ++deletedShaders; };
  glShaderSource = [](GLuint, GLsizei, const GLchar * const *, const GLint *) {};
  glCompileShader = [](GLuint) {};
  glGetShaderiv = [](GLuint, GLenum parameter, GLint * value)
  {
    *value = parameter == GL_COMPILE_STATUS && compileSuccess ? GL_TRUE : GL_FALSE;
  };
  glGetShaderInfoLog = [](GLuint, GLsizei, GLsizei *, GLchar *) {};
  glAttachShader = [](GLuint, GLuint) {};
  glDetachShader = [](GLuint, GLuint) {};
  glLinkProgram = [](GLuint) { ++linkCalls; };
  glGetProgramiv = [](GLuint, GLenum parameter, GLint * value)
  {
    *value = parameter == GL_LINK_STATUS && linkSuccess ? GL_TRUE : GL_FALSE;
  };
  glGetProgramInfoLog = [](GLuint, GLsizei, GLsizei *, GLchar *) {};
  glUseProgram = [](GLuint program) { boundProgram = program; };
  glGenVertexArrays = [](GLsizei, GLuint * array) { *array = nextVertexArray++; };
  glDeleteVertexArrays = [](GLsizei, const GLuint *) { ++deletedVertexArrays; };
  glBindVertexArray = [](GLuint array) { boundVertexArray = array; };
  glGetUniformLocation = [](GLuint, const GLchar *) -> GLint { return 0; };
  glUniformMatrix4fv = [](GLint, GLsizei, GLboolean, const GLfloat *) {};
  glEnable = [](GLenum) {};
  glDrawArrays = [](GLenum, GLint, GLsizei) {};

  GetFileManager().Mount("RenderPluginGLData/Shaders", CreateDirectoryMountPoint(OPENGL_TEST_SHADERS));
}
} // namespace

//--------------------------------------------
//
// Selects a GLFW context for drawing and clears the selector on teardown.
//
// 1. Verify no OpenGL instance is active and create a GLFW window.
// 2. Construct OpenGL for the window and verify it becomes active with glClear available.
// 3. Clear the color buffer and expect GL_NO_ERROR.
// 4. Destroy the OpenGL instance and verify the active pointer is null.
//
//--------------------------------------------
TEST_CASE("OpenGL selects a real context and clears it on teardown", "[OpenGL]")
{
  REQUIRE(OpenGL::GetActiveOpenGL() == nullptr);
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  {
    OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
    REQUIRE(OpenGL::GetActiveOpenGL() == &active);
    REQUIRE(glClear != nullptr);
    glClear(GL_COLOR_BUFFER_BIT);
    CHECK(glGetError() == GL_NO_ERROR);
  }
  CHECK(OpenGL::GetActiveOpenGL() == nullptr);
}

//--------------------------------------------
//
// Releases temporary shader and program handles on each build path.
//
// 1. Create a GLFW context, install GL stubs, and attach Cube.vert and Fallback.frag.
// 2. Run each section with a fresh program and check its outcome.
//    Success releases both shaders, retains the program, and rejects a second link.
//    Compilation failure deletes one shader and the program before linking.
//    Link failure deletes both shaders and the program after one link attempt.
//
//--------------------------------------------
TEST_CASE("OpenGL releases temporary shaders and failed program handles", "[OpenGL]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs();
  Program program;
  program.AttachShader("RenderPluginGLData/Shaders/Cube.vert")
    .AttachShader("RenderPluginGLData/Shaders/Fallback.frag");

  SECTION("Successful link releases the stages and retains the program")
  {
    REQUIRE(program.Link());
    CHECK(deletedShaders == 2);
    CHECK(deletedPrograms == 0);
    CHECK_FALSE(program.Link());
    CHECK(linkCalls == 1);
  }

  SECTION("Compilation failure releases the candidate shader and program")
  {
    compileSuccess = false;
    CHECK_FALSE(program.Link());
    CHECK_FALSE(static_cast<bool>(program));
    CHECK(deletedShaders == 1);
    CHECK(deletedPrograms == 1);
    CHECK(linkCalls == 0);
  }

  SECTION("Link failure releases both stages and the candidate program")
  {
    linkSuccess = false;
    CHECK_FALSE(program.Link());
    CHECK_FALSE(static_cast<bool>(program));
    CHECK(deletedShaders == 2);
    CHECK(deletedPrograms == 1);
    CHECK(linkCalls == 1);
  }
}

//--------------------------------------------
//
// Keeps cube pipeline programs and vertex arrays independent.
//
// 1. Install GL stubs in a GLFW context. Create two default pipelines and one with MissingMaterial.mat.
// 2. Draw with each default pipeline and verify distinct program and VAO bindings.
// 3. Expect the missing material draw to fail. Draw again with the first pipeline without relinking.
// 4. On normal teardown, expect two program deletions and three VAO deletions.
// 5. In a separate run, abandon the first pipeline. Verify only the second can still draw
//    and expect one program deletion and two VAO deletions at teardown.
//
//--------------------------------------------
TEST_CASE("Each OpenGL cube pipeline retains its own program and VAO", "[OpenGL]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs();
  const Render::Cube cube;
  const Mat4f transform;
  unsigned expectedDeletedPrograms = 2;
  unsigned expectedDeletedArrays = 3;
  {
    CubePipeline first;
    CubePipeline second;
    CubePipeline missingMaterial("MissingMaterial.mat");
    CHECK(linkCalls == 2);
    REQUIRE(first.Draw(cube, transform, transform));
    CHECK(boundProgram == 1);
    CHECK(boundVertexArray == 1);
    REQUIRE(second.Draw(cube, transform, transform));
    CHECK(boundProgram == 2);
    CHECK(boundVertexArray == 2);
    CHECK_FALSE(missingMaterial.Draw(cube, transform, transform));
    REQUIRE(first.Draw(cube, transform, transform));
    CHECK(boundProgram == 1);
    CHECK(boundVertexArray == 1);
    CHECK(linkCalls == 2);

    SECTION("Normal teardown deletes the pipeline resources")
    {
      CHECK(deletedPrograms == 0);
      CHECK(deletedVertexArrays == 0);
    }

    SECTION("An unavailable context abandons only the affected pipeline")
    {
      first.Abandon();
      CHECK_FALSE(first.Draw(cube, transform, transform));
      REQUIRE(second.Draw(cube, transform, transform));
      expectedDeletedPrograms = 1;
      expectedDeletedArrays = 2;
    }
  }
  CHECK(deletedPrograms == expectedDeletedPrograms);
  CHECK(deletedVertexArrays == expectedDeletedArrays);
}
