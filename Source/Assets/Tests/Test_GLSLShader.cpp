#include <filesystem>
#include <fstream>
#include <memory>
#include <string_view>

#include <Assets.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Files/FileManager.hpp>
#include <Files/MountPoint.hpp>

namespace
{
using namespace Assets;
using namespace GameFramework;

//--------------------------------------------
//
// Check source loading through the virtual file system.
//
// 1. Mount valid stages, a compound name and invalid inputs.
// 2. Verify stage selection, BOM removal, borrowed storage and rejected reads.
//
//--------------------------------------------
TEST_CASE("GLSL source loading resolves the final extension", "[GLSLShader]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Stages";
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

  const std::shared_ptr<GLSLShader> vertex = GLSLShader::ReadText("Stages/test.vert");
  const std::shared_ptr<GLSLShader> fragment = GLSLShader::ReadText("Stages/test.gl.frag");
  const std::shared_ptr<GLSLShader> geometry = GLSLShader::ReadText("Stages/test.geom");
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
} // namespace
