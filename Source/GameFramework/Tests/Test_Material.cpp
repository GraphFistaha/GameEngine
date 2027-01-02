//=========================================
/// \file Test_Material.cpp
/// \brief Exercises JSON material reads and writes through virtual paths.
//=========================================
#include <filesystem>
#include <fstream>
#include <memory>
#include <type_traits>

#include <Render/Materials/Material.hpp>
#include <Assets/AssetsRegistry.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Files/FileStream.hpp>

namespace
{
using namespace GameFramework;

static_assert(!std::is_default_constructible_v<Material>);
static_assert(!std::is_move_assignable_v<Material>);
static_assert(!std::is_abstract_v<Material>);

//--------------------------------------------
//
// Reads a multiline material and round trips its logical shader path.
//
// 1. Register Color.frag, a multiline source material and an empty destination.
// 2. Read Source.mat directly by virtual path and expect the logical path Color.frag.
// 3. Serialize it into Copy.mat and read the output back with the same shader path.
// 4. Remove the database and verify both materials retained the shader identity.
//
//--------------------------------------------
TEST_CASE("Material JSON preserves the logical fragment shader", "[Material]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "RoundTrip";
  std::filesystem::create_directories(root);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Color.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Source.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Copy.mat\n";
  std::ofstream(root / "Source.mat") << "{\n\n  \"fragmentShader\": \"Color.frag\"\n}\n";
  std::ofstream(root / "Copy.mat").close();
  GetAssetsRegistry().LoadDatabase(root);

  const std::shared_ptr<Material> material = Material::ReadText("Source.mat");
  REQUIRE(material);
  CHECK(material->GetFragmentShader().GetPath() == "Color.frag");
  {
    const TextFileWriterUPtr output = OpenTextFileWrite(root / "Copy.mat");
    REQUIRE(output);
    Material::WriteText(*output, *material);
  }
  const std::shared_ptr<Material> copy = Material::ReadText("Copy.mat");
  REQUIRE(copy);
  CHECK(copy != material);
  const Asset shader = GetAssetsRegistry().GetAsset("Color.frag");
  REQUIRE(shader);
  GetAssetsRegistry().DeleteDatabase(root);
  CHECK(copy->GetFragmentShader().GetPath() == "Color.frag");
  CHECK(copy->GetFragmentShader().GetType() == AssetTypes::ShaderSource);
  CHECK(copy->GetFragmentShader().GetUUID() == shader.GetUUID());
  CHECK(material->GetFragmentShader().GetUUID() == shader.GetUUID());
}

//--------------------------------------------
//
// Rejects malformed documents and invalid shader references.
//
// 1. Register a known fragment shader and a picture, then mount a writable material.
// 2. Expect an empty path, a missing file and invalid documents or references to return null.
// 3. Replace the contents with valid JSON and expect ReadText to return the registered path.
//
//--------------------------------------------
TEST_CASE("Invalid material documents never publish partial data", "[Material]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Invalid";
  std::filesystem::create_directories(root);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Valid.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Picture;Picture.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Invalid.mat\n";
  const std::filesystem::path path = root / "Invalid.mat";
  std::ofstream(path).close();
  GetAssetsRegistry().LoadDatabase(root);
  CHECK_FALSE(Material::ReadText({}));
  CHECK_FALSE(Material::ReadText("Absent.mat"));

  for (const char * document :
       {"", "{", "{}", "[]", R"({"fragmentShader":42})", R"({"fragmentShader":""})",
        R"({"fragmentShader":"Unknown.frag"})", R"({"fragmentShader":"Picture.frag"})",
        R"({"fragmentShader":"Valid.frag"} trailing)"})
  {
    CAPTURE(document);
    std::ofstream(path, std::ios::trunc) << document;
    CHECK_FALSE(Material::ReadText("Invalid.mat"));
  }
  std::ofstream(path, std::ios::trunc) << R"({"fragmentShader":"Valid.frag"})";
  const std::shared_ptr<Material> repaired = Material::ReadText("Invalid.mat");
  REQUIRE(repaired);
  GetAssetsRegistry().DeleteDatabase(root);
  CHECK(repaired->GetFragmentShader().GetPath() == "Valid.frag");
}
} // namespace
