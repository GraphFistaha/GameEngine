//=========================================
/// \file Test_Programs.cpp
/// \brief Checks OpenGL program and pipeline lifetimes with stubbed GL calls.
//=========================================
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <Render/Materials/MaterialCacheRegistration.hpp>
#include <Assets/AssetsRegistry.hpp>
#include <Shaders/BuiltinShaders.hpp>
#include <catch2/catch_test_macros.hpp>
#include <DrawCall.hpp>
#include <Files/FileManager.hpp>
#include <PluginInterfaces/OpenGLContext.hpp>
#include <Shaders/Program.h>
#include <Render3D/CubePipeline.hpp>
#include <Render3D/Scene3D.hpp>
#include <Tests/TestWindow.hpp>

namespace RenderPluginGL::Tests
{
using namespace GameFramework;

//--------------------------------------------
//
// Creates a real context while the caller keeps the window plugin loaded.
//
//--------------------------------------------
WindowUPtr CreateTestWindow(IPluginLoader & loader, int id)
{
  auto * factory = dynamic_cast<IOpenGLWindowFactory *>(loader.GetInstance());
  REQUIRE(factory);
  WindowUPtr window = factory->NewOpenGLWindow(id, "OpenGL program test", 128, 128,
                                               OpenGLContextRequirements{4, 3, 24});
  REQUIRE(window);
  return window;
}

} // namespace RenderPluginGL::Tests

namespace
{
using namespace GameFramework;
using namespace RenderPluginGL;
using RenderPluginGL::Tests::CreateTestWindow;

GLuint nextProgram = 1;
GLuint nextShader = 1;
GLuint boundProgram = 0;
// Each entry records the GL operation, current program and payload.
using GLCalls = std::vector<std::tuple<std::string_view, GLuint, GLfloat>>;
// Each test owns its trace until all GL tables containing the callbacks have gone away.
GLCalls * recordedCalls = nullptr;
unsigned deletedPrograms = 0;
unsigned deletedShaders = 0;
unsigned linkCalls = 0;
bool compileSuccess = true;
bool linkSuccess = true;
std::vector<GLenum> stages;

//--------------------------------------------
//
// Use the production catalog with the same virtual prefix as the installed renderer.
//
//--------------------------------------------
void LoadBuiltinShaders()
{
  if (!BuiltinShaders::Get(BuiltinShaders::CubeVertex))
  {
    const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_SHADERS).parent_path();
    GetAssetsRegistry().LoadDatabase(root);
    GetFileManager().Mount("RenderPluginGLData", CreateDirectoryMountPoint(root));
  }
}

//--------------------------------------------
//
// Installs independent fake handles and status checks for each test run.
//
//--------------------------------------------
void InstallGLStubs(GLCalls & calls)
{
  recordedCalls = &calls;
  nextProgram = nextShader = 1;
  boundProgram = 0;
  calls.clear();
  stages.clear();
  deletedPrograms = deletedShaders = linkCalls = 0;
  compileSuccess = linkSuccess = true;

  glCreateProgram = []() -> GLuint
  {
    return nextProgram++;
  };
  glCreateShader = [](GLenum stage) -> GLuint
  {
    stages.push_back(stage);
    return nextShader++;
  };
  glDeleteProgram = [](GLuint)
  {
    ++deletedPrograms;
  };
  glDeleteShader = [](GLuint)
  {
    ++deletedShaders;
  };
  glShaderSource = [](GLuint, GLsizei, const GLchar * const *, const GLint *) {};
  glCompileShader = [](GLuint) {};
  glGetShaderiv = [](GLuint, GLenum parameter, GLint * value)
  {
    *value = parameter == GL_COMPILE_STATUS && compileSuccess ? GL_TRUE : GL_FALSE;
  };
  glGetShaderInfoLog = [](GLuint, GLsizei, GLsizei *, GLchar *) {};
  glAttachShader = [](GLuint, GLuint) {};
  glDetachShader = [](GLuint, GLuint) {};
  glLinkProgram = [](GLuint)
  {
    ++linkCalls;
  };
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
      recordedCalls->emplace_back("modelUniform", boundProgram, matrix[12]);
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
      recordedCalls->emplace_back("legacyDraw", boundProgram, 0.0f);
    }
  };

  glMultiDrawElementsIndirect =
    [](GLenum mode, GLenum type, const void * offset, GLsizei count, GLsizei stride)
  {
    REQUIRE(mode == GL_TRIANGLES);
    REQUIRE(type == GL_UNSIGNED_INT);
    REQUIRE(count == 1);
    REQUIRE((stride == 0 || stride == sizeof(MultiDrawElementsCommand)));
    const GLintptr byteOffset = reinterpret_cast<GLintptr>(offset);
    REQUIRE(byteOffset % sizeof(MultiDrawElementsCommand) == 0);
    MultiDrawElementsCommand command{};
    glGetBufferSubData(GL_DRAW_INDIRECT_BUFFER, byteOffset, sizeof(command), &command);
    REQUIRE(command.count == 36);
    REQUIRE(command.firstIndex == 0);
    REQUIRE(command.baseVertex == 0);
    REQUIRE(command.instanceCount > 0);
    REQUIRE(command.instanceCount <= 10'000);
    GLint vao = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    REQUIRE(vao != 0);
    recordedCalls->emplace_back("vao", boundProgram, static_cast<GLfloat>(vao));
    recordedCalls->emplace_back("draw", boundProgram, static_cast<GLfloat>(byteOffset));
    std::vector<InstanceData> models(command.instanceCount);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, command.baseInstance * sizeof(InstanceData),
                       command.instanceCount * sizeof(InstanceData), models.data());
    REQUIRE(glGetError() == GL_NO_ERROR);
    for (const InstanceData & model : models)
    {
      recordedCalls->emplace_back("model", boundProgram, model.transform.m[12]);
    }
  };

  LoadBuiltinShaders();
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
  MaterialCacheRegistration registration;
  Program program;
  program.AttachShader(CubeGeometryCache::GetVertexShader())
    .AttachShader(BuiltinShaders::Get(BuiltinShaders::FallbackFragment));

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
// Check the asset boundary and source lifetime before compilation.
//
// 1. Resolve the cube vertex asset and a geometry fixture through the file manager.
// 2. Reject invalid metadata and unsupported stages before allocating a program.
// 3. Change a geometry file between attachments without registering a cache.
// 4. Check that each builder uploads its own snapshot and the correct stages.
//
//--------------------------------------------
TEST_CASE("Program preprocesses uncached shader sources at attachment", "[OpenGL][GLSLShader]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
  const Asset vertex = CubeGeometryCache::GetVertexShader();
  REQUIRE(vertex.GetType() == AssetTypes::ShaderSource);
  REQUIRE(vertex.GetUUID() == BuiltinShaders::CubeVertex);
  const Asset fragment = BuiltinShaders::Get(BuiltinShaders::FallbackFragment);
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "Geometry";
  std::filesystem::create_directories(root);
  std::ofstream(root / "test.geom") << "void main() {}";
  GetFileManager().Mount("Geometry", CreateDirectoryMountPoint(root));
  const Asset geometry(AssetTypes::ShaderSource, Uuid::MakeRandomUuid(), "Geometry/test.geom");
  Program first;
  Program second;
  const Asset wrong(AssetTypes::Material, vertex.GetUUID(), vertex.GetPath());
  const Asset unsupported(AssetTypes::ShaderSource, Uuid::MakeRandomUuid(), "test.txt");
  const Asset empty(AssetTypes::ShaderSource, vertex.GetUUID(), {});
  const Asset invalidId(AssetTypes::ShaderSource, {}, vertex.GetPath());
  for (const Asset & invalid : {Asset{}, wrong, unsupported, empty, invalidId})
  {
    CHECK_FALSE(first.AttachShader(vertex).AttachShader(invalid).Link());
    CHECK(nextProgram == 1);
  }
  first.AttachShader(vertex).AttachShader(geometry).AttachShader(fragment);
  std::ofstream(root / "test.geom") << "void main() { /* changed */ }";
  second.AttachShader(geometry);
  glShaderSource = [](GLuint, GLsizei count, const GLchar * const * data, const GLint * sizes)
  {
    REQUIRE(count == 1);
    REQUIRE(sizes);
    const std::string_view text(data[0], static_cast<std::size_t>(sizes[0]));
    CHECK((text.find("changed") != std::string_view::npos) == (stages.size() == 4));
  };
  REQUIRE(first.Link());
  CHECK(stages == std::vector<GLenum>{GL_VERTEX_SHADER, GL_GEOMETRY_SHADER, GL_FRAGMENT_SHADER});
  REQUIRE(second.Link());
  CHECK(stages.size() == 4);
}

//--------------------------------------------
//
// Keeps cube pipeline programs and material groups independent.
//
// 1. Create two pipelines for Fallback.frag and reject Missing.frag before linking.
// 2. Bind both pipelines in turn. Expect distinct program handles and groups and two links.
// 3. Rebind the first pipeline and expect a stable group and no additional link.
// 4. Expect both programs to be released, except for an abandoned pipeline.
//
//--------------------------------------------
TEST_CASE("Each OpenGL cube pipeline retains its own program and material group", "[OpenGL]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
  const Mat4f transform;
  MaterialCacheRegistration registration;
  const Asset fallback = BuiltinShaders::Get(BuiltinShaders::FallbackFragment);
  const Asset missing(AssetTypes::ShaderSource, Uuid::MakeRandomUuid(), "Missing.frag");
  unsigned expectedDeletions = 2;
  {
    const auto first = CubePipeline::Create(fallback);
    const auto second = CubePipeline::Create(fallback);
    REQUIRE(first);
    REQUIRE(second);
    CHECK_FALSE(CubePipeline::Create(missing));
    CHECK(linkCalls == 2);
    const MaterialGroup group = first->GetMaterialGroup();
    CHECK(group != second->GetMaterialGroup());
    first->Bind(transform, transform);
    CHECK(boundProgram == 1);
    second->Bind(transform, transform);
    CHECK(boundProgram == 2);
    first->Bind(transform, transform);
    CHECK(first->GetMaterialGroup() == group);
    CHECK(Recorded("draw").empty());
    CHECK(linkCalls == 2);

    SECTION("Normal teardown deletes the pipeline resources")
    {
      CHECK(deletedPrograms == 0);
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
}

//--------------------------------------------
//
// Groups interleaved cubes by shader and reuses programs until device teardown.
//
// 1. Register two materials for Red.frag and one for Blue.frag. Submit six alternating cubes.
// 2. Expect two links beyond fallback, one binding and camera upload per shader, and one
//    indirect draw per group with matching transforms, regardless of which group is first.
// 3. Draw an empty frame, then draw one red cube. Expect no stale geometry or relinking.
// 4. In a separate window, draw the same material and expect independent GPU resources.
// 5. Force a custom link failure twice. Check fallback grouping and no deletes after abandonment.
// 6. Fail the fallback link, submit unassigned and valid cubes and expect only the valid draw.
//
//--------------------------------------------
TEST_CASE("Scene3D groups cubes by shader and caches device-local pipelines", "[OpenGL][Material]")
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
  MaterialCacheRegistration registration;
  GetAssetsRegistry().LoadDatabase(root);
  registration.Preload();
  const Asset red = GetAssetsRegistry().GetAsset("Red.mat");
  const Asset alias = GetAssetsRegistry().GetAsset("Alias.mat");
  const Asset blue = GetAssetsRegistry().GetAsset("Blue.mat");
  REQUIRE(red);
  REQUIRE(alias);
  REQUIRE(blue);

  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
  const Render::Cube first({1, 0, 0}, red.GetUUID());
  {
    Scene3D scene;
    scene.BeginFrame();
    {
      const Render::Scene3DUPtr submission = scene.Acquire();
      submission->AddCube(first);
      submission->AddCube(Render::Cube({2, 0, 0}, blue.GetUUID()));
      submission->AddCube(Render::Cube({3, 0, 0}, alias.GetUUID()));
      submission->AddCube(Render::Cube({4, 0, 0}, blue.GetUUID()));
      submission->AddCube(Render::Cube({5, 0, 0}, red.GetUUID()));
      submission->AddCube(Render::Cube({6, 0, 0}, blue.GetUUID()));
    }
    REQUIRE(linkCalls == 3);
    scene.Draw();
    REQUIRE(Recorded("program").size() == 2);
    const std::vector<GLfloat> vaos = Recorded("vao");
    REQUIRE(vaos.size() == 2);
    CHECK(vaos.front() == vaos.back());
    CHECK(Recorded("draw") == std::vector<GLfloat>{0, sizeof(MultiDrawElementsCommand)});
    CHECK(Recorded("legacyDraw").empty());
    CHECK(Recorded("modelUniform").empty());
    for (GLuint program : {2u, 3u})
    {
      CHECK(Recorded("program", program).size() == 1);
      CHECK(Recorded("view", program).size() == 1);
      CHECK(Recorded("projection", program).size() == 1);
      CHECK(Recorded("draw", program).size() == 1);
    }
    CHECK(Recorded("model", 2) == std::vector<GLfloat>{1, 3, 5});
    CHECK(Recorded("model", 3) == std::vector<GLfloat>{2, 4, 6});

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
  REQUIRE(active.Activate());
  InstallGLStubs(calls);
  const PFNGLDELETEBUFFERSPROC deleteBuffers = glDeleteBuffers;
  const PFNGLDELETEVERTEXARRAYSPROC deleteArrays = glDeleteVertexArrays;
  {
    Scene3D scene;
    linkSuccess = false;
    for (int frame = 0; frame < 2; ++frame)
    {
      scene.BeginFrame();
      scene.Acquire()->AddCube(first);
      scene.Acquire()->AddCube(Render::Cube());
      scene.Draw();
    }
    CHECK(linkCalls == 2);
    CHECK(Recorded("draw", 1).size() == 2);
    CHECK(Recorded("model", 1) == std::vector<GLfloat>{1, 0, 1, 0});
    scene.Abandon();
    glDeleteBuffers = [](GLsizei, const GLuint *)
    {
      FAIL_CHECK("Buffer deletion after context loss");
    };
    glDeleteVertexArrays = [](GLsizei, const GLuint *)
    {
      FAIL_CHECK("VAO deletion after context loss");
    };
  }
  CHECK(deletedPrograms == 1);
  glDeleteBuffers = deleteBuffers;
  glDeleteVertexArrays = deleteArrays;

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
// 1. Mount three distinct fragment shaders and matching materials, then preload the cache.
// 2. Submit 10,000 cubes cycling through the three materials and clear the setup trace.
// 3. Draw once. Expect three program binds, a shared VAO and three uploads of each camera matrix.
// 4. Expect 10,000 transformations and three indirect draws, with no fallback draws or additional links.
// 5. Submit all 10,000 with a single material and expect one draw starting at offset zero.
//
//--------------------------------------------
TEST_CASE("Scene3D binds three pipelines for 10000 interleaved cubes", "[OpenGL][Material]")
{
  constexpr size_t cubeCount = 10'000;
  std::array<Uuid, 3> materials;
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
  MaterialCacheRegistration registration;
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
      submission->AddCube(
        Render::Cube({static_cast<float>(i), 0, 0}, materials[i % materials.size()]));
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
  CHECK(Recorded("draw").size() == materials.size());
  CHECK(Recorded("legacyDraw").empty());
  CHECK(Recorded("modelUniform").empty());
  for (size_t i = 0; i < materials.size(); ++i)
  {
    const std::vector<GLfloat> models = Recorded("model", static_cast<GLuint>(i + 2));
    REQUIRE(models.size() == (cubeCount - i + materials.size() - 1) / materials.size());
    CHECK(models.front() == i);
    CHECK(models.back() == i + (models.size() - 1) * materials.size());
  }
  CHECK(Recorded("draw", 1).empty());
  CHECK(linkCalls == materials.size() + 1);

  calls.clear();
  scene.BeginFrame();
  {
    const Render::Scene3DUPtr submission = scene.Acquire();
    const Render::Cube cube({1, 0, 0}, materials.front());
    for (size_t i = 0; i < cubeCount; ++i)
    {
      submission->AddCube(cube);
    }
  }
  scene.Draw();
  CHECK(Recorded("draw") == std::vector<GLfloat>{0});
  CHECK(Recorded("model", 2).size() == cubeCount);
}

//--------------------------------------------
//
// Draws a high-instance fallback batch with the actual vertex and fragment shaders.
//
// 1. Mount Cube.vert and Fallback.frag and submit 10,000 unassigned cubes.
// 2. Draw with a real driver and query the number of generated triangles.
// 3. Verify twelve triangles per cube, a magenta center pixel and no OpenGL errors.
//
//--------------------------------------------
TEST_CASE("Scene3D draws 10000 real cube instances with the fallback shader", "[OpenGL][Indirect]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  MaterialCacheRegistration registration;
  LoadBuiltinShaders();
  Scene3D scene;
  scene.BeginFrame();
  constexpr GLuint cubeCount = 10'000;
  {
    const Render::Scene3DUPtr submission = scene.Acquire();
    const Render::Cube outside({4, 0, 0}, {});
    for (GLuint i = 1; i < cubeCount; ++i)
    {
      submission->AddCube(outside);
    }
    submission->AddCube(Render::Cube());
  }

  glViewport(0, 0, 128, 128);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  GLuint query = 0;
  glGenQueries(1, &query);
  glBeginQuery(GL_PRIMITIVES_GENERATED, query);
  scene.Draw();
  glEndQuery(GL_PRIMITIVES_GENERATED);
  GLuint triangles = 0;
  glGetQueryObjectuiv(query, GL_QUERY_RESULT, &triangles);
  glDeleteQueries(1, &query);
  CHECK(triangles == 12 * cubeCount);
  std::array<GLubyte, 4> pixel{};
  glReadPixels(64, 64, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
  CHECK(pixel[0] == 255);
  CHECK(pixel[1] == 0);
  CHECK(pixel[2] == 255);
  CHECK(glGetError() == GL_NO_ERROR);
}

//--------------------------------------------
//
// Each attachment owns the final source submitted to GL.
//
// 1. Reject a bad macro before allocating a program.
// 2. Queue two variants of the same shader, then change the caller's macro string.
// 3. Check each GL upload for the original define and absence of the other variant.
//
//--------------------------------------------
TEST_CASE("Program submits independent shader variants", "[OpenGL][ShaderPreprocessor]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  GLCalls calls;
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  InstallGLStubs(calls);
  MaterialCacheRegistration registration;
  const Asset shader = BuiltinShaders::Get(BuiltinShaders::FallbackFragment);
  Program first;
  Program second;
  CHECK_FALSE(first.AttachShader(shader, {"BAD NAME"}).Link());
  CHECK(nextProgram == 1);

  std::string name = "FIRST";
  first.AttachShader(shader, {name});
  name = "OTHER";
  second.AttachShader(shader, {name});
  glShaderSource = [](GLuint id, GLsizei count, const GLchar * const * data, const GLint * sizes)
  {
    REQUIRE(count == 1);
    REQUIRE(sizes);
    REQUIRE(sizes[0] > 0);
    const std::string_view text(data[0], static_cast<std::size_t>(sizes[0]));
    CHECK(text.starts_with("#version"));
    CHECK((text.find("#define FIRST\n") != std::string_view::npos) == (id == 1));
    CHECK((text.find("#define OTHER\n") != std::string_view::npos) == (id == 2));
    recordedCalls->emplace_back("upload", id, 0.0f);
  };
  REQUIRE(first.Link());
  REQUIRE(second.Link());
  CHECK(Recorded("upload").size() == 2);
}

//--------------------------------------------
//
// Compile an included GLSL function under a stage-local define with the real driver.
//
// 1. Mount vertex and fragment shaders and an unregistered include.
// 2. Require the define only in the fragment stage and include its function twice.
// 3. Expect successful compilation and linking without GL errors.
//
//--------------------------------------------
TEST_CASE("OpenGL compiles included code with stage-local defines", "[OpenGL][ShaderPreprocessor]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  MaterialCacheRegistration registration;
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "Variants";
  std::filesystem::create_directories(root);
  std::ofstream(root / "test.vert") << "#version 430 core\n#ifdef COLOR\n#error leaked\n#endif\n"
                                       "void main() { gl_Position = vec4(0.0); }";
  std::ofstream(root / "test.frag") << "#version 430 core\n#include <Variants/color.glsl>\n"
                                       "#include <Variants/color.glsl>\nout vec4 result;\n"
                                       "void main() { result = color(); }";
  std::ofstream(root / "color.glsl") << "#ifdef COLOR\nvec4 color() { return vec4(1.0); }\n"
                                        "#else\n#error missing\n#endif";
  GetFileManager().Mount("Variants", CreateDirectoryMountPoint(root));
  const Asset vertex(AssetTypes::ShaderSource, Uuid::MakeRandomUuid(), "Variants/test.vert");
  const Asset fragment(AssetTypes::ShaderSource, Uuid::MakeRandomUuid(), "Variants/test.frag");
  Program program;
  REQUIRE(program.AttachShader(vertex).AttachShader(fragment, {"COLOR"}).Link());
  CHECK(glGetError() == GL_NO_ERROR);
}
