//=========================================
/// \file Test_Material.cpp
/// \brief Exercises JSON material authoring through the asset cache.
//=========================================
#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <type_traits>

#include <Assets.hpp>
#include <Assets/AssetsRegistry.hpp>
#include <Files/FileStream.hpp>

namespace
{
using namespace Assets;
using namespace GameFramework;

static_assert(!std::is_default_constructible_v<Material>);
static_assert(!std::is_move_assignable_v<Material>);
static_assert(!std::is_abstract_v<Material>);

//--------------------------------------------
//
// Reads a multiline material and round trips its logical shader path.
//
// 1. Register Color.frag, a multiline source material and an empty destination.
// 2. Load the source through MaterialCache and expect the logical path Color.frag.
// 3. Serialize it into the destination, reload by its own UUID and expect the same path.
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

  MaterialCache cache;
  const Asset * source = GetAssetsRegistry().GetAsset("Source.mat");
  const Asset * destination = GetAssetsRegistry().GetAsset("Copy.mat");
  REQUIRE(source);
  REQUIRE(destination);
  const auto material = cache.Load<Material>(source, false /*async*/);
  REQUIRE(material);
  CHECK(material->GetFragmentShader() == "Color.frag");
  {
    const TextFileWriterUPtr output = OpenTextFileWrite(root / "Copy.mat");
    REQUIRE(output);
    Material::WriteText(*output, *material);
  }
  const auto copy = cache.Load<Material>(destination);
  REQUIRE(copy);
  CHECK(copy != material);
  CHECK(copy->GetFragmentShader() == "Color.frag");
}

//--------------------------------------------
//
// Rejects malformed documents and invalid shader references.
//
// 1. Register a known fragment shader and a picture, then mount a writable material.
// 2. Replace its contents with each malformed document or invalid reference in turn.
// 3. For each fresh cache, expect both load and lookup to return null.
// 4. Repair the file. Expect the existing cache to remember failure and a fresh cache to load it.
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
  const Asset * asset = GetAssetsRegistry().GetAsset("Invalid.mat");
  REQUIRE(asset);

  for (const char * document : {"", "{", "{}", "[]", R"({"fragmentShader":42})",
                                R"({"fragmentShader":""})", R"({"fragmentShader":"Unknown.frag"})",
                                R"({"fragmentShader":"Picture.frag"})",
                                R"({"fragmentShader":"Valid.frag"} trailing)"})
  {
    CAPTURE(document);
    std::ofstream(path, std::ios::trunc) << document;
    MaterialCache cache;
    CHECK_FALSE(cache.Load<Material>(asset));
    CHECK_FALSE(cache.Get<Material>(asset));
    std::ofstream(path, std::ios::trunc) << R"({"fragmentShader":"Valid.frag"})";
    CHECK_FALSE(cache.Load<Material>(asset, false /*async*/));
    MaterialCache fresh;
    const auto repaired = fresh.Load<Material>(asset);
    REQUIRE(repaired);
    CHECK(repaired->GetFragmentShader() == "Valid.frag");
  }
}
} // namespace
