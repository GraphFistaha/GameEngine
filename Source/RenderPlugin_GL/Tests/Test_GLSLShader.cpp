//=========================================
/// \file    Test_GLSLShader.cpp
/// \brief   Checks uncached GLSL reading without an OpenGL context.
//=========================================
#include <filesystem>
#include <fstream>
#include <memory>
#include <string_view>

#include <Shaders/GLSLShader.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Files/FileManager.hpp>
#include <Files/MountPoint.hpp>

namespace
{
using namespace RenderPluginGL;
using namespace GameFramework;

//--------------------------------------------
//
// Check source loading through the virtual file system.
//
// 1. Mount valid stages, a compound name and invalid inputs.
// 2. Verify stage selection, BOM removal, borrowed storage and rejected reads.
//
//--------------------------------------------
TEST_CASE("GLSL source loading resolves the final extension", "[GLSLReader]")
{
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "Stages";
  std::filesystem::create_directories(root);
  for (const char * name : {"test.vert", "test.gl.frag", "test.geom", "test.txt", "test"})
  {
    std::ofstream(root / name, std::ios::binary) << "\xEF\xBB\xBF"
                                                    "void main() {}\n";
  }
  std::ofstream(root / "empty.vert").close();
  std::ofstream(root / "bom.vert", std::ios::binary) << "\xEF\xBB\xBF";
  std::ofstream(root / "null.vert", std::ios::binary) << "before" << '\0' << "after";
  GetFileManager().Mount("Stages", CreateDirectoryMountPoint(root));

  const std::unique_ptr<GLSLShader> vertex = GLSLShader::ReadText("Stages/test.vert");
  const std::unique_ptr<GLSLShader> fragment = GLSLShader::ReadText("Stages/test.gl.frag");
  const std::unique_ptr<GLSLShader> geometry = GLSLShader::ReadText("Stages/test.geom");
  REQUIRE(vertex);
  REQUIRE(fragment);
  REQUIRE(geometry);
  CHECK(vertex->GetStage() == ShaderStage::Vertex);
  CHECK(fragment->GetStage() == ShaderStage::Fragment);
  CHECK(geometry->GetStage() == ShaderStage::Geometry);
  CHECK(vertex->GetSource() == "void main() {}\n");
  const std::string_view view = vertex->GetSource();
  CHECK(view.data() == vertex->GetSource().data());

  for (const char * name :
       {"test.txt", "test", "missing.frag", "empty.vert", "bom.vert", "null.vert"})
  {
    CAPTURE(name);
    CHECK_FALSE(GLSLShader::ReadText(std::filesystem::path("Stages") / name));
  }
}

//--------------------------------------------
//
// Verify that each attachment can read fresh text.
//
// 1. Mount an empty stage and expect a failed read.
// 2. Supply valid text and keep its snapshot during a second read.
// 3. Check that the second read sees edits and the first stays unchanged.
//
//--------------------------------------------
TEST_CASE("GLSL reading retries failures and observes file edits", "[GLSLReader]")
{
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "Retry";
  std::filesystem::create_directories(root);
  std::ofstream(root / "test.vert").close();
  GetFileManager().Mount("Retry", CreateDirectoryMountPoint(root));
  CHECK_FALSE(GLSLShader::ReadText("Retry/test.vert"));
  std::ofstream(root / "test.vert") << "first";
  const std::unique_ptr<GLSLShader> first = GLSLShader::ReadText("Retry/test.vert");
  REQUIRE(first);
  std::ofstream(root / "test.vert") << "second";
  const std::unique_ptr<GLSLShader> second = GLSLShader::ReadText("Retry/test.vert");
  REQUIRE(second);
  CHECK(first->GetSource() == "first");
  CHECK(second->GetSource() == "second");
}
} // namespace
