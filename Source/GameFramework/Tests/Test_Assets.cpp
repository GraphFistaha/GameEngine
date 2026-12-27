//=========================================
/// \file    Test_Assets.cpp
/// \brief   Checks asset values and registry lifetimes.
//=========================================
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <Assets/AssetsRegistry.hpp>
#include <Assets/Utils.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Files/FileStream.hpp>

static const std::filesystem::path s_testDir = "./AssetsTest";
static constexpr std::wstring_view s_MainModule = L"MainData";
static constexpr std::wstring_view s_ModModule1 = L"Mod1";
static constexpr std::wstring_view s_ModModule2 = L"Mod2";

namespace
{

//--------------------------------------------
//
// Writes a manifest row with a fresh UUID.
//
//--------------------------------------------
void WriteAssetToBase(std::ofstream & f, GameFramework::AssetType type, std::filesystem::path path)
{
  f << GameFramework::Uuid::MakeRandomUuid().ToString() << ";"
    << GameFramework::details::AssetTypeToString(type) << ";" << path.string() << std::endl;
}

/// Owns the base and override manifests for registry tests.
struct TestContext final
{
  /// Creates the test manifests.
  TestContext();
  /// Removes the test directory.
  ~TestContext();
};

//--------------------------------------------
//
// Builds manifests with overlapping virtual paths.
//
//--------------------------------------------
TestContext::TestContext()
{
  using namespace GameFramework;
  std::error_code ec;
  std::filesystem::create_directory(s_testDir, ec);
  if (ec)
  {
    auto msg = ec.message();
    throw std::runtime_error("Failed to create test directory");
  }
  std::filesystem::create_directory(s_testDir / s_MainModule);
  {
    std::ofstream f(s_testDir / s_MainModule / ".assetList");
    f << "uuid;type;path" << std::endl;
    WriteAssetToBase(f, AssetType::ShaderBinary, "Shaders/cube_frag.spv");
    WriteAssetToBase(f, AssetType::ShaderBinary, "Shaders/cube_vert.spv");
    WriteAssetToBase(f, AssetType::Picture, "Textures/Cube.png");
    WriteAssetToBase(f, AssetType::Picture, "Textures/Cube_n.png");
  }
  std::filesystem::create_directory(s_testDir / s_ModModule1);
  {
    std::ofstream f(s_testDir / s_ModModule1 / ".assetList");
    f << "uuid;type;path" << std::endl;
    WriteAssetToBase(f, AssetType::ShaderBinary, "Shaders/cube_frag.spv");
    WriteAssetToBase(f, AssetType::Picture, "Textures/Cube.png");
  }
  std::filesystem::create_directory(s_testDir / s_ModModule2);
  {
    std::ofstream f(s_testDir / s_ModModule2 / ".assetList");
    f << "uuid;type;path" << std::endl;
    WriteAssetToBase(f, AssetType::ShaderBinary, "Shaders/cube_vert.spv");
    WriteAssetToBase(f, AssetType::Picture, "Textures/Cube.png");
  }
}

//--------------------------------------------
//
// Removes the manifests after the suite finishes.
//
//--------------------------------------------
TestContext::~TestContext()
{
  std::error_code ec;
  std::filesystem::remove_all(s_testDir, ec);
}

static ::TestContext ctx;
} // namespace

using namespace GameFramework;

//--------------------------------------------
//
// Resolves a shader across mounted databases.
//
// 1. Load the base manifest and both overrides.
// 2. Expect the fragment shader to be a binary shader.
// 3. Unload all three databases.
//
//--------------------------------------------
TEST_CASE("Upload databases", "[AssetsRegistry]")
{
  GetAssetsRegistry().LoadDatabase(s_testDir / s_MainModule);
  GetAssetsRegistry().LoadDatabase(s_testDir / s_ModModule1);
  GetAssetsRegistry().LoadDatabase(s_testDir / s_ModModule2);

  auto * asset = GetAssetsRegistry().GetAsset("Shaders/cube_frag.spv");
  REQUIRE(asset != nullptr);
  REQUIRE(asset->GetType() == AssetType::ShaderBinary);

  GetAssetsRegistry().DeleteDatabase(s_testDir / s_MainModule);
  GetAssetsRegistry().DeleteDatabase(s_testDir / s_ModModule1);
  GetAssetsRegistry().DeleteDatabase(s_testDir / s_ModModule2);
}

static_assert(std::is_default_constructible_v<Asset>);
static_assert(std::is_copy_constructible_v<Asset>);
static_assert(std::is_copy_assignable_v<Asset>);
static_assert(!std::is_convertible_v<Asset, bool>);

//--------------------------------------------
//
// Copies and replaces independent metadata values.
//
// 1. Check every field of a default asset.
// 2. Copy and move an asset with a long path through construction and assignment.
// 3. Replace its path repeatedly and verify self-assignment preserves the metadata.
//
//--------------------------------------------
TEST_CASE("Asset values own their metadata", "[Asset]")
{
  Asset value;
  CHECK_FALSE(value);
  CHECK(value.GetUUID().IsNull());
  CHECK(value.GetPath().empty());
  CHECK(value.GetType() == AssetType::Unknown);

  const Uuid id = Uuid::MakeRandomUuid();
  const std::filesystem::path path = std::string(128, 'a') + ".mat";
  const Asset source(AssetType::Material, id, path);
  REQUIRE(source);
  Asset copy(source);
  Asset moved(std::move(copy));
  CHECK(moved.GetUUID() == id);
  CHECK(moved.GetPath() == path);
  value = std::move(moved);
  CHECK(value.GetUUID() == id);
  CHECK(value.GetPath() == path);
  for (int i = 0; i < 4; ++i)
  {
    value = Asset(AssetType::Text, {}, path / "replacement.txt");
    CHECK(value.GetPath() == path / "replacement.txt");
    value = source;
  }
  value = value;
  CHECK(value.GetType() == AssetType::Material);
  CHECK(value.GetPath() == path);
  CHECK(value.GetUUID() == id);
}

//--------------------------------------------
//
// Reads UUID bytes only from complete records.
//
// 1. Write a random UUID and a single trailing byte.
// 2. Expect the original UUID on the first read.
// 3. Expect the short read to leave the destination unchanged.
//
//--------------------------------------------
TEST_CASE("Binary UUID reads preserve complete identifiers", "[Uuid]")
{
  const auto file = s_testDir / "uuid.bin";
  const Uuid id = Uuid::MakeRandomUuid();
  {
    auto writer = OpenBinaryFileWrite(file);
    writer->WriteValue(id);
    writer->WriteValue('x');
  }
  auto reader = OpenBinaryFileRead(file);
  Uuid result;
  REQUIRE(reader->ReadValue(result) == 16);
  REQUIRE(result == id);
  CHECK(reader->ReadValue(result) == 1);
  CHECK(result == id);
}
