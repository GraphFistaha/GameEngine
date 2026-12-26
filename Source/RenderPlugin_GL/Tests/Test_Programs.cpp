//=========================================
/// \file Test_Programs.cpp
/// \brief Checks OpenGL program and pipeline lifetimes with stubbed GL calls.
//=========================================
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <Assets.hpp>
#include <Assets/AssetsRegistry.hpp>
#include <Files/FileManager.hpp>
#include <Render3D/Scene3D.hpp>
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
WindowUPtr CreateTestWindow(IPluginLoader & loader, int id = 1)
{
  auto * factory = dynamic_cast<IOpenGLWindowFactory *>(loader.GetInstance());
  REQUIRE(factory);
  WindowUPtr window = factory->NewOpenGLWindow(id, "OpenGL program test", 128, 128, OpenGLContextRequirements{});
  REQUIRE(window);
  return window;
}

GLuint nextProgram = 1;
GLuint nextShader = 1;
GLuint nextVertexArray = 1;
GLuint boundProgram = 0;
// Each entry records the GL operation, current program and payload.
using GLCalls = std::vector<std::tuple<std::string_view, GLuint, GLfloat>>;
// Each test owns its trace until all GL tables containing the callbacks have gone away.
GLCalls * recordedCalls = nullptr;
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
void InstallGLStubs(GLCalls & calls)
{
  recordedCalls = &calls;
  nextProgram = nextShader = nextVertexArray = 1;
  boundProgram = 0;
  calls.clear();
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
  glUseProgram = [](GLuint program)
  {
    boundProgram = program;
    recordedCalls->emplace_back("program", program, 0.0f);
  };
  glGenVertexArrays = [](GLsizei, GLuint * array) { *array = nextVertexArray++; };
  glDeleteVertexArrays = [](GLsizei, const GLuint *) { ++deletedVertexArrays; };
  glBindVertexArray = [](GLuint array)
  {
    recordedCalls->emplace_back("vao", boundProgram, static_cast<GLfloat>(array));
  };
  glGetUniformLocation = [](GLuint, const GLchar * name) -> GLint
  {
    const std::string_view uniform(name);
    if (uniform == "uModel")
    {
      return 0;
    }
    if (uniform == "uView")
    {
      return 1;
    }
    return uniform == "uProjection" ? 2 : -1;
  };
  glUniformMatrix4fv = [](GLint location, GLsizei, GLboolean, const GLfloat * matrix)
  {
    if (location == 0)
    {
      recordedCalls->emplace_back("model", boundProgram, matrix[12]);
    }
    if (location == 1)
    {
      recordedCalls->emplace_back("view", boundProgram, 0.0f);
    }
    if (location == 2)
    {
      recordedCalls->emplace_back("projection", boundProgram, 0.0f);
    }
  };
  glEnable = [](GLenum) {};
  glDrawArrays = [](GLenum mode, GLint first, GLsizei count)
  {
    if (mode == GL_TRIANGLES && first == 0 && count == 36)
    {
      recordedCalls->emplace_back("draw", boundProgram, 0.0f);
    }
  };

  GetFileManager().Mount("RenderPluginGLData/Shaders", CreateDirectoryMountPoint(OPENGL_TEST_SHADERS));
}

//--------------------------------------------
//
// Returns the recorded values for one GL operation, optionally restricted to one program.
//
//--------------------------------------------
std::vector<GLfloat> Recorded(std::string_view operation, GLuint program = 0)
{
  std::vector<GLfloat> values;
  for (const auto & [name, id, value] : *recordedCalls)
  {
    if (name == operation && (!program || id == program))
    {
      values.push_back(value);
    }
  }
  return values;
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
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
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
// 1. Create two pipelines for Fallback.frag and reject Missing.frag without a VAO.
// 2. Bind both pipelines in turn. Expect distinct program and VAO handles and two links.
// 3. Rebind the first pipeline, draw one cube and expect no additional link.
// 4. Expect both programs and VAOs to be released, except for an abandoned pipeline.
//
//--------------------------------------------
TEST_CASE("Each OpenGL cube pipeline retains its own program and VAO", "[OpenGL]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
  const Mat4f transform;
  unsigned expectedDeletions = 2;
  {
    const auto first = CubePipeline::Create("RenderPluginGLData/Shaders/Fallback.frag");
    const auto second = CubePipeline::Create("RenderPluginGLData/Shaders/Fallback.frag");
    REQUIRE(first);
    REQUIRE(second);
    CHECK_FALSE(CubePipeline::Create("RenderPluginGLData/Shaders/Missing.frag"));
    CHECK(linkCalls == 2);
    first->Bind(transform, transform);
    CHECK(boundProgram == 1);
    second->Bind(transform, transform);
    CHECK(boundProgram == 2);
    first->Bind(transform, transform);
    first->Draw(transform);
    CHECK(Recorded("vao") == std::vector<GLfloat>{1, 2, 1});
    CHECK(Recorded("draw", 1).size() == 1);
    CHECK(linkCalls == 2);

    SECTION("Normal teardown deletes the pipeline resources")
    {
      CHECK(deletedPrograms == 0);
      CHECK(deletedVertexArrays == 0);
    }

    SECTION("Context loss abandons only the affected pipeline")
    {
      first->Abandon();
      second->Bind(transform, transform);
      CHECK(boundProgram == 2);
      expectedDeletions = 1;
    }
  }
  CHECK(deletedPrograms == expectedDeletions);
  CHECK(deletedVertexArrays == expectedDeletions);
}

//--------------------------------------------
//
// Sorts interleaved cubes by shader and reuses programs until device teardown.
//
// 1. Register two materials for Red.frag and one for Blue.frag. Submit six alternating cubes.
// 2. Expect two links beyond fallback, one binding and camera upload per shader, and one
//    matching model and draw per cube, regardless of which group is first.
// 3. Draw an empty frame, then draw one red cube. Expect no stale geometry or relinking.
// 4. In a separate window, draw the same material and expect independent GPU resources.
// 5. Force a custom link failure twice and expect one attempted link and fallback draws.
// 6. Fail the fallback link, submit unassigned and valid cubes and expect only the valid draw.
//
//--------------------------------------------
TEST_CASE("Scene3D sorts cubes by shader and caches device-local pipelines", "[OpenGL][Material]")
{
  const std::filesystem::path root = OPENGL_TEST_MATERIALS;
  std::filesystem::create_directories(root);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Red.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Blue.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Red.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Alias.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Blue.mat\n";
  std::ofstream(root / "Red.mat") << R"({"fragmentShader":"Red.frag"})";
  std::ofstream(root / "Alias.mat") << R"({"fragmentShader":"Red.frag"})";
  std::ofstream(root / "Blue.mat") << R"({"fragmentShader":"Blue.frag"})";
  std::ofstream(root / "Red.gl.frag") << "void main() {}";
  std::ofstream(root / "Blue.gl.frag") << "void main() {}";
  Assets::CacheRegistration registration;
  GetAssetsRegistry().LoadDatabase(root);
  registration.Preload();
  const Asset * red = GetAssetsRegistry().GetAsset("Red.mat");
  const Asset * alias = GetAssetsRegistry().GetAsset("Alias.mat");
  const Asset * blue = GetAssetsRegistry().GetAsset("Blue.mat");
  REQUIRE(red);
  REQUIRE(alias);
  REQUIRE(blue);

  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
  const Render::Cube first({1, 0, 0}, red->GetUUID());
  {
    Scene3D scene;
    scene.BeginFrame();
    {
      const Render::Scene3DUPtr submission = scene.Acquire();
      submission->AddCube(first);
      submission->AddCube(Render::Cube({2, 0, 0}, blue->GetUUID()));
      submission->AddCube(Render::Cube({3, 0, 0}, alias->GetUUID()));
      submission->AddCube(Render::Cube({4, 0, 0}, blue->GetUUID()));
      submission->AddCube(Render::Cube({5, 0, 0}, red->GetUUID()));
      submission->AddCube(Render::Cube({6, 0, 0}, blue->GetUUID()));
    }
    REQUIRE(linkCalls == 3);
    scene.Draw();
    REQUIRE(Recorded("program").size() == 2);
    CHECK(Recorded("vao").size() == 2);
    CHECK(Recorded("draw").size() == 6);
    for (GLuint program : {2u, 3u})
    {
      CHECK(Recorded("program", program).size() == 1);
      CHECK(Recorded("view", program).size() == 1);
      CHECK(Recorded("projection", program).size() == 1);
      CHECK(Recorded("draw", program).size() == 3);
    }
    std::vector<GLfloat> redModels = Recorded("model", 2);
    std::vector<GLfloat> blueModels = Recorded("model", 3);
    std::ranges::sort(redModels);
    std::ranges::sort(blueModels);
    CHECK(redModels == std::vector<GLfloat>{1, 3, 5});
    CHECK(blueModels == std::vector<GLfloat>{2, 4, 6});

    calls.clear();
    scene.BeginFrame();
    scene.Draw();
    CHECK(calls.empty());
    scene.BeginFrame();
    scene.Acquire()->AddCube(first);
    scene.Draw();
    CHECK(linkCalls == 3);
    CHECK(Recorded("draw", 2).size() == 1);
    CHECK(Recorded("draw").size() == 1);
  }
  CHECK(deletedPrograms == 3);
  CHECK(deletedVertexArrays == 3);
  {
    const WindowUPtr other = CreateTestWindow(*loader, 2);
    OpenGL otherGL(dynamic_cast<IOpenGLContext &>(*other));
    InstallGLStubs(calls);
    Scene3D scene;
    scene.BeginFrame();
    scene.Acquire()->AddCube(first);
    scene.Draw();
    CHECK(linkCalls == 2);
    CHECK(Recorded("draw", 2).size() == 1);
  }
  CHECK(deletedPrograms == 2);
  CHECK(deletedVertexArrays == 2);
  REQUIRE(active.Activate());
  InstallGLStubs(calls);
  {
    Scene3D scene;
    linkSuccess = false;
    for (int frame = 0; frame < 2; ++frame)
    {
      scene.BeginFrame();
      scene.Acquire()->AddCube(first);
      scene.Draw();
    }
    CHECK(linkCalls == 2);
    CHECK(Recorded("draw", 1).size() == 2);
    scene.Abandon();
  }
  CHECK(deletedPrograms == 1);
  CHECK(deletedVertexArrays == 0);

  InstallGLStubs(calls);
  linkSuccess = false;
  Scene3D scene;
  linkSuccess = true;
  scene.BeginFrame();
  scene.Acquire()->AddCube(Render::Cube());
  scene.Acquire()->AddCube(first);
  scene.Draw();
  CHECK(Recorded("draw").size() == 1);
  CHECK(Recorded("model", 2) == std::vector<GLfloat>{1});
}

//--------------------------------------------
//
// Bounds pipeline changes for a large opaque scene.
//
// 1. Mount five distinct fragment shaders and matching materials, then preload the cache.
// 2. Submit 10,000 cubes cycling through the five materials and clear the setup trace.
// 3. Draw once. Expect five program and VAO binds and five uploads of each camera matrix.
// 4. Expect 10,000 model uploads and draws, with no fallback draws or additional links.
//
//--------------------------------------------
TEST_CASE("Scene3D binds five pipelines for 10000 interleaved cubes", "[OpenGL][Material]")
{
  constexpr size_t cubeCount = 10'000;
  std::array<Uuid, 5> materials;
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "LargeScene";
  std::filesystem::create_directories(root);
  {
    std::ofstream manifest(root / ".assetList");
    manifest << "uuid;type;path\n";
    for (size_t i = 0; i < materials.size(); ++i)
    {
      const std::string name = "Batch" + std::to_string(i);
      materials[i] = Uuid::MakeRandomUuid();
      manifest << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;" << name << ".frag\n"
               << materials[i].ToString() << ";Material;" << name << ".mat\n";
      std::ofstream(root / (name + ".mat")) << "{\"fragmentShader\":\"" << name << ".frag\"}";
      std::ofstream(root / (name + ".gl.frag")) << "void main() {}";
    }
  }
  Assets::CacheRegistration registration;
  GetAssetsRegistry().LoadDatabase(root);
  registration.Preload();
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
  Scene3D scene;
  scene.BeginFrame();
  {
    const Render::Scene3DUPtr submission = scene.Acquire();
    for (size_t i = 0; i < cubeCount; ++i)
    {
      submission->AddCube(Render::Cube({static_cast<float>(i), 0, 0}, materials[i % materials.size()]));
    }
  }
  REQUIRE(linkCalls == materials.size() + 1);
  calls.clear();
  scene.Draw();
  CHECK(Recorded("program").size() == materials.size());
  CHECK(Recorded("vao").size() == materials.size());
  CHECK(Recorded("view").size() == materials.size());
  CHECK(Recorded("projection").size() == materials.size());
  CHECK(Recorded("model").size() == cubeCount);
  CHECK(Recorded("draw").size() == cubeCount);
  CHECK(Recorded("draw", 1).empty());
  CHECK(linkCalls == materials.size() + 1);
}
