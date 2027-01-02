//=========================================
/// \file Test_MaterialDraw.cpp
/// \brief Verifies textured cube batching and material sampling on the active driver.
//=========================================
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <tuple>

#include <Assets/AssetsRegistry.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <DrawCall.hpp>
#include <Files/FileManager.hpp>
#include <Render/Materials/MaterialCacheRegistration.hpp>
#include <Render3D/Scene3D.hpp>
#include <Shaders/BuiltinShaders.hpp>
#include <Tests/TestWindow.hpp>
#include <Tests/Textures/ContextTrace.hpp>
#include <Textures/MaterialData.hpp>

namespace
{
using namespace GameFramework;
using namespace RenderPluginGL;

//--------------------------------------------
//
// Draw two materials with one shader and verify command grouping and slot selection.
//
// 1. Mount a red-over-blue image plus normal and blue diffuse-only materials sharing a sampling shader.
// 2. Submit red, blue and an offscreen red cube and forward the draw to the real driver.
// 3. Force a missing entry point for the fallback case. Otherwise check UV orientation and cyan.
// 4. Read the commands and SSBO. Expect one multi-draw with two red instances and one blue,
//    a shared red handle pair and a missing normal only on the blue cube.
//
//--------------------------------------------
TEST_CASE("Scene3D batches nonconsecutive material matches and samples named slots",
          "[OpenGL][Textures][Material]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  const bool disableBindless = GENERATE(false, true);
  CAPTURE(disableBindless);
  if (disableBindless)
  {
    glGetTextureSamplerHandleARB = nullptr;
    REQUIRE_FALSE(active.SupportsBindlessTextures());
  }

  if (!BuiltinShaders::Get(BuiltinShaders::CubeVertex))
  {
    const std::filesystem::path shaders = std::filesystem::path(OPENGL_TEST_SHADERS).parent_path();
    GetAssetsRegistry().LoadDatabase(shaders);
    GetFileManager().Mount("RenderPluginGLData", CreateDirectoryMountPoint(shaders));
  }
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "MaterialDraw";
  std::filesystem::create_directories(root);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;SampleSlots.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Warm.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Cold.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Picture;Warm.ppm\n"
    << Uuid::MakeRandomUuid().ToString() << ";Picture;Cold.ppm\n"
    << Uuid::MakeRandomUuid().ToString() << ";Picture;Direction.ppm\n";
  std::ofstream(root / "Warm.mat") << R"({"fragmentShader":"SampleSlots.frag","textures":[
    {"slot":"normal","path":"Direction.ppm"},{"slot":"diffuse","path":"Warm.ppm","sampler":{"minFilter":"nearest","magFilter":"nearest"}}]})";
  std::ofstream(root / "Cold.mat") << R"({"fragmentShader":"SampleSlots.frag","textures":[
    {"slot":"diffuse","path":"Cold.ppm"}]})";
  std::ofstream(root / "Warm.ppm", std::ios::binary)
    << "P6\n1 2\n255\n"
    << '\xff' << '\0' << '\0' << '\0' << '\0' << '\xff';
  std::ofstream(root / "Cold.ppm", std::ios::binary) << "P6\n1 1\n255\n" << '\0' << '\0' << '\xff';
  std::ofstream(root / "Direction.ppm", std::ios::binary) << "P6\n1 1\n255\n"
                                                          << '\0' << '\xff' << '\0';
  std::ofstream(root / "SampleSlots.gl.frag") << R"(#version 430 core
#include <Shaders/Textures/MaterialTexture.frag>
in vec2 uv;
out vec4 fragColor;
void main()
{
    vec4 diffuse = material_diffuse(uv);
    fragColor = vec4(diffuse.r, material_normal(uv).z * 0.5 + 0.5, diffuse.b, 1.0);
}
)";
  MaterialCacheRegistration registration;
  GetAssetsRegistry().LoadDatabase(root);
  registration.Preload();
  const Asset warm = GetAssetsRegistry().GetAsset("Warm.mat");
  const Asset cold = GetAssetsRegistry().GetAsset("Cold.mat");
  REQUIRE(warm);
  REQUIRE(cold);

  Scene3D scene;
  scene.BeginFrame();
  {
    const Render::Scene3DUPtr submission = scene.Acquire();
    submission->AddCube(Render::Cube({-0.625f, 0, 0}, warm.GetUUID()));
    submission->AddCube(Render::Cube({0.625f, 0, 0}, cold.GetUUID()));
    submission->AddCube(Render::Cube({4, 0, 0}, warm.GetUUID()));
  }
  using DrawTrace = std::tuple<PFNGLMULTIDRAWELEMENTSINDIRECTPROC, unsigned, GLsizei>;
  DrawTrace stats{glMultiDrawElementsIndirect, 0, 0};
  const auto trace = Tests::AttachTrace(stats);
  const auto & [draw, calls, commands] = stats;
  glMultiDrawElementsIndirect =
    [](GLenum mode, GLenum type, const void * offset, GLsizei count, GLsizei stride)
  {
    auto & [forward, submissions, total] = Tests::ActiveTrace<DrawTrace>();
    ++submissions;
    total += count;
    forward(mode, type, offset, count, stride);
  };
  glViewport(0, 0, 128, 128);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  scene.Draw();
  glMultiDrawElementsIndirect = draw;
  GetAssetsRegistry().DeleteDatabase(root);
  std::array<GLubyte, 4> left{};
  std::array<GLubyte, 4> right{};
  std::array<GLubyte, 4> secondRow{};
  // With the identity projection Cube.vert negates clip Y, so the top UV row has lower window Y.
  glReadPixels(24, 48, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, left.data());
  glReadPixels(24, 80, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, secondRow.data());
  glReadPixels(104, 64, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, right.data());
  REQUIRE(glGetError() == GL_NO_ERROR);
  REQUIRE(calls == 1);
  if (!active.SupportsBindlessTextures())
  {
    CHECK(commands == 1);
    CHECK(left == std::array<GLubyte, 4>{255, 0, 255, 255});
    CHECK(right == left);
    return;
  }
  CHECK(left == std::array<GLubyte, 4>{255, 0, 0, 255});
  CHECK(secondRow == std::array<GLubyte, 4>{0, 0, 255, 255});
  CHECK(right == std::array<GLubyte, 4>{0, 255, 255, 255});
  REQUIRE(commands == 2);
  std::array<MultiDrawElementsCommand, 2> draws{};
  std::array<InstanceData, 3> instances{};
  glGetBufferSubData(GL_DRAW_INDIRECT_BUFFER, 0, sizeof(draws), draws.data());
  glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof(instances), instances.data());
  REQUIRE(glGetError() == GL_NO_ERROR);
  CHECK(draws[0].baseInstance == 0);
  CHECK(draws[1].baseInstance == draws[0].instanceCount);
  const MultiDrawElementsCommand & red = draws[0].instanceCount == 2 ? draws[0] : draws[1];
  const MultiDrawElementsCommand & blue = draws[0].instanceCount == 2 ? draws[1] : draws[0];
  REQUIRE(red.instanceCount == 2);
  REQUIRE(blue.instanceCount == 1);
  REQUIRE(red.baseInstance <= 1);
  REQUIRE(blue.baseInstance <= 2);
  const MaterialData & a = instances[red.baseInstance].material;
  const MaterialData & b = instances[blue.baseInstance].material;
  CHECK(instances[red.baseInstance + 1].material == a);
  CHECK(a.diffuseTexture != TextureHandle{});
  CHECK(a.normalTexture != TextureHandle{});
  CHECK(a.diffuseTexture != a.normalTexture);
  CHECK(b.diffuseTexture != TextureHandle{});
  CHECK(b.diffuseTexture != a.diffuseTexture);
  CHECK(b.normalTexture == TextureHandle{});
}
} // namespace
