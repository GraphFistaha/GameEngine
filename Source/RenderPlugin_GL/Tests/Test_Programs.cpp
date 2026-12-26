//=========================================
/// \file Test_Programs.cpp
/// \brief Checks OpenGL program and pipeline lifetimes with stubbed GL calls.
//=========================================
#include <catch2/catch_test_macros.hpp>

#include <Files/FileManager.hpp>
#include <Program.hpp>
#include <Render3D/CubePipeline.hpp>

//--------------------------------------------
//
// Selects an empty table for the headless tests to populate.
//
//--------------------------------------------
RenderPluginGL::OpenGL::OpenGL() noexcept
  : Base{}
  , m_context(nullptr)
{
  s_active = this;
}

namespace
{
using namespace GameFramework;
using namespace RenderPluginGL;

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

TEST_CASE("OpenGL clears the selector on teardown and failed activation", "[OpenGL]")
{
  REQUIRE(OpenGL::GetActiveOpenGL() == nullptr);
  {
    OpenGL active;
    REQUIRE(OpenGL::GetActiveOpenGL() == &active);
    CHECK(glClear == nullptr);
  }
  CHECK(OpenGL::GetActiveOpenGL() == nullptr);

  OpenGL unavailable;
  CHECK_FALSE(unavailable.Activate());
  CHECK(OpenGL::GetActiveOpenGL() == nullptr);
}

TEST_CASE("OpenGL releases temporary shaders and failed program handles", "[OpenGL]")
{
  OpenGL active;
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

TEST_CASE("Each OpenGL cube pipeline retains its own program and VAO", "[OpenGL]")
{
  OpenGL active;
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
