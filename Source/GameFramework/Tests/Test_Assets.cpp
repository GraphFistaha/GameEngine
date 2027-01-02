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

#include <Assets/AssetSlot.hpp>
#include <Assets/AssetsRegistry.hpp>
#include <Assets/AssetTypes.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Files/FileStream.hpp>
#include <Render/Primitive3d/Cube.hpp>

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
    << type.GetString() << ";" << path.string() << std::endl;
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
    WriteAssetToBase(f, AssetTypes::ShaderBinary, "Shaders/cube_frag.spv");
    WriteAssetToBase(f, AssetTypes::ShaderBinary, "Shaders/cube_vert.spv");
    WriteAssetToBase(f, AssetTypes::Picture, "Textures/Cube.png");
    WriteAssetToBase(f, AssetTypes::Picture, "Textures/Cube_n.png");
    WriteAssetToBase(f, AssetTypes::Material, "Materials/Slot.mat");
  }
  std::filesystem::create_directory(s_testDir / s_ModModule1);
  {
    std::ofstream f(s_testDir / s_ModModule1 / ".assetList");
    f << "uuid;type;path" << std::endl;
    WriteAssetToBase(f, AssetTypes::ShaderBinary, "Shaders/cube_frag.spv");
    WriteAssetToBase(f, AssetTypes::Picture, "Textures/Cube.png");
  }
  std::filesystem::create_directory(s_testDir / s_ModModule2);
  {
    std::ofstream f(s_testDir / s_ModModule2 / ".assetList");
    f << "uuid;type;path" << std::endl;
    WriteAssetToBase(f, AssetTypes::ShaderBinary, "Shaders/cube_vert.spv");
    WriteAssetToBase(f, AssetTypes::Picture, "Textures/Cube.png");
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
// Restores the previous entry when an overriding database is removed.
//
// 1. Load a texture and resolve its UUID.
// 2. Load two overrides and check the latest path and original UUID independently.
// 3. Remove the overrides and verify the original entry returns.
// 4. Remove the base and verify misses and previously copied metadata.
//
//--------------------------------------------
TEST_CASE("Registry lookups return independent metadata", "[AssetsRegistry]")
{
  const std::filesystem::path path = "Textures/Cube.png";
  AssetsRegistry & registry = GetAssetsRegistry();
  registry.LoadDatabase(s_testDir / s_MainModule);
  const Asset base = registry.GetAsset(path);
  REQUIRE(base);
  registry.LoadDatabase(s_testDir / s_ModModule1);
  const Asset first = registry.GetAsset(path);
  CHECK(registry.GetAsset("Shaders/cube_frag.spv").GetType() == AssetTypes::ShaderBinary);
  registry.LoadDatabase(s_testDir / s_ModModule2);
  const Asset second = registry.GetAsset(path);
  CHECK(first);
  CHECK(second);
  CHECK(first.GetUUID() != base.GetUUID());
  CHECK(second.GetUUID() != first.GetUUID());
  CHECK(second.GetUUID() != base.GetUUID());
  const Asset byId = registry.GetAsset(base.GetUUID());
  CHECK(byId.GetPath() == path);
  CHECK(byId.GetUUID() == base.GetUUID());

  registry.DeleteDatabase(s_testDir / s_ModModule2);
  CHECK(registry.GetAsset(path).GetUUID() == first.GetUUID());
  registry.DeleteDatabase(s_testDir / s_ModModule1);
  CHECK(registry.GetAsset(path).GetUUID() == base.GetUUID());
  registry.DeleteDatabase(s_testDir / s_MainModule);
  for (const Asset & missing : {registry.GetAsset(path), registry.GetAsset(base.GetUUID())})
  {
    CHECK_FALSE(missing);
    CHECK(missing.GetUUID().IsNull());
    CHECK(missing.GetType() == AssetTypes::Unknown);
    CHECK(missing.GetPath().empty());
  }
  CHECK(second.GetPath() == path);
  CHECK(byId.GetType() == AssetTypes::Picture);
  CHECK(byId.GetPath() == path);
}

static_assert(std::is_same_v<decltype(GetAssetsRegistry().GetAsset(Uuid{})), Asset>);
static_assert(
  std::is_same_v<decltype(GetAssetsRegistry().GetAsset(std::filesystem::path{})), Asset>);
static_assert(std::is_same_v<decltype(std::declval<const AssetSlot &>().GetAsset()), Asset>);
static_assert(std::is_same_v<decltype(std::declval<const Render::Cube &>().GetMaterial()), Asset>);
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
  CHECK(value.GetType() == AssetTypes::Unknown);

  const Uuid id = Uuid::MakeRandomUuid();
  const std::filesystem::path path = std::string(128, 'a') + ".mat";
  const Asset source(AssetTypes::Material, id, path);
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
    value = Asset(AssetTypes::Text, {}, path / "replacement.txt");
    CHECK(value.GetPath() == path / "replacement.txt");
    value = source;
  }
  value = value;
  CHECK(value.GetType() == AssetTypes::Material);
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
  const std::filesystem::path file = s_testDir / "uuid.bin";
  const Uuid id = Uuid::MakeRandomUuid();
  {
    BinaryFileWriterUPtr writer = OpenBinaryFileWrite(file);
    writer->WriteValue(id);
    writer->WriteValue('x');
  }
  BinaryFileReaderUPtr reader = OpenBinaryFileRead(file);
  Uuid result;
  REQUIRE(reader->ReadValue(result) == 16);
  REQUIRE(result == id);
  CHECK(reader->ReadValue(result) == 1);
  CHECK(result == id);
}

//--------------------------------------------
//
// Keeps typed material selections independent of the catalog.
//
// 1. Select a material by path and UUID and reject missing and wrong-type entries.
// 2. Copy the slot and build a cube before removing the database.
// 3. Clear the original slot and verify the snapshots retain their metadata.
//
//--------------------------------------------
TEST_CASE("Slots and cubes retain their own materials", "[AssetSlot]")
{
  AssetsRegistry & registry = GetAssetsRegistry();
  registry.LoadDatabase(s_testDir / s_MainModule);
  AssetSlot slot(AssetTypes::Material);
  CHECK_FALSE(slot.GetAsset());
  CHECK_FALSE(Render::Cube{}.GetMaterial());
  slot.SetAsset("Materials/Slot.mat");
  const Asset selected = slot.GetAsset();
  REQUIRE(selected);
  const Uuid id = selected.GetUUID();
  slot.ClearAsset();
  CHECK_FALSE(slot.GetAsset());
  slot.SetAsset(id);
  CHECK(slot.GetAsset().GetUUID() == id);
  slot.SetAsset("Textures/Cube.png");
  slot.SetAsset(registry.GetAsset("Textures/Cube.png").GetUUID());
  slot.SetAsset("Missing.mat");
  slot.SetAsset(Uuid::MakeRandomUuid());
  CHECK(slot.GetAsset().GetUUID() == id);
  const AssetSlot copy = slot;
  const Render::Cube cube({1, 2, 3}, id);
  registry.DeleteDatabase(s_testDir / s_MainModule);
  CHECK(slot.GetAsset().GetUUID() == id);
  slot.ClearAsset();
  CHECK_FALSE(slot.GetAsset());
  CHECK(selected.GetPath() == "Materials/Slot.mat");
  CHECK(copy.GetAsset().GetUUID() == id);
  CHECK(cube.GetMaterial().GetUUID() == id);
}

//--------------------------------------------
//
// Round-trips populated and empty slots through UUID records.
//
// 1. Write a selected slot, an empty slot and a partial UUID.
// 2. Read back the selection and then verify the null record clears it.
// 3. Restore the selection and verify a short read leaves it intact.
//
//--------------------------------------------
TEST_CASE("Asset slots preserve the binary UUID format", "[AssetSlot]")
{
  AssetsRegistry & registry = GetAssetsRegistry();
  registry.LoadDatabase(s_testDir / s_MainModule);
  const std::filesystem::path file = s_testDir / "slot.bin";
  AssetSlot slot(AssetTypes::Material);
  slot.SetAsset("Materials/Slot.mat");
  const Uuid id = slot.GetAsset().GetUUID();
  REQUIRE_FALSE(id.IsNull());
  {
    BinaryFileWriterUPtr writer = OpenBinaryFileWrite(file);
    writer->WriteValue(slot);
    slot.ClearAsset();
    writer->WriteValue(slot);
    writer->WriteValue('x');
  }
  BinaryFileReaderUPtr reader = OpenBinaryFileRead(file);
  CHECK(reader->ReadValue(slot) == 16);
  CHECK(slot.GetAsset().GetUUID() == id);
  CHECK(reader->ReadValue(slot) == 16);
  CHECK_FALSE(slot.GetAsset());
  slot.SetAsset(id);
  CHECK(reader->ReadValue(slot) == 1);
  CHECK(slot.GetAsset().GetUUID() == id);
  registry.DeleteDatabase(s_testDir / s_MainModule);
}

//--------------------------------------------
//
// Resolve custom categories only after registration.
//
// 1. Load a mixture of malformed, unregistered and valid entries.
// 2. Register the name twice and check that metadata requires a reload.
// 3. Check all indexes, slot validation and category lifetime after removal.
//
//--------------------------------------------
TEST_CASE("Custom asset categories require registration before loading", "[Assets]")
{
  AssetsRegistry & registry = GetAssetsRegistry();
  const AssetType custom{"Tests.Weapon"};
  REQUIRE_FALSE(registry.IsAssetTypeRegistered(custom));
  CHECK_FALSE(registry.RegisterAssetType({}));
  CHECK_FALSE(registry.RegisterAssetType(AssetType{"Unknown"}));
  CHECK(registry.GetAssetType("Tests.Weapon") == AssetTypes::Unknown);
  CHECK(registry.GetAssetType("ShaderSource") == AssetTypes::ShaderSource);
  const Uuid id = Uuid::MakeRandomUuid();
  const Asset invalid(custom, id, "Rifle.weapon");
  CHECK_FALSE(invalid);
  CHECK(invalid.GetType() == AssetTypes::Unknown);
  CHECK(invalid.GetUUID().IsNull());
  CHECK(invalid.GetPath().empty());
  AssetSlot early(custom);

  const std::filesystem::path folder = s_testDir / "Custom";
  std::filesystem::create_directories(folder);
  {
    std::ofstream file(folder / ".assetList");
    file << "uuid;type;path\nmalformed\n"
         << id.ToString() << ";Tests.Weapon;Rifle.weapon\n"
         << Uuid::MakeRandomUuid().ToString() << ";;Empty.data\n"
         << Uuid::MakeRandomUuid().ToString() << ";Matrial;Typo.mat\n";
    WriteAssetToBase(file, AssetTypes::Text, "Weapon.txt");
  }
  registry.LoadDatabase(folder);
  CHECK_FALSE(registry.GetAsset(id));
  CHECK_FALSE(registry.GetAsset("Rifle.weapon"));
  CHECK_FALSE(registry.GetAsset("Empty.data"));
  CHECK_FALSE(registry.GetAsset("Typo.mat"));
  CHECK(registry.GetAsset("Weapon.txt"));
  CHECK(registry.GetAssetsByType(AssetTypes::Unknown).empty());
  REQUIRE(registry.RegisterAssetType(custom));
  CHECK(registry.RegisterAssetType(custom));
  CHECK(registry.GetAssetType("Tests.Weapon") == custom);
  CHECK_FALSE(registry.GetAssetType("tests.weapon"));
  CHECK(registry.GetAssetsByType(custom).empty());
  CHECK_FALSE(registry.GetAsset(id));
  registry.DeleteDatabase(folder);
  registry.LoadDatabase(folder);
  CHECK(registry.GetAsset(id).GetType() == custom);
  CHECK(registry.GetAsset("Rifle.weapon").GetUUID() == id);
  CHECK(registry.GetAssetsByType(custom).size() == 1);
  early.SetAsset(id);
  CHECK_FALSE(early.GetAsset());
  AssetSlot slot(custom);
  slot.SetAsset(id);
  slot.SetAsset("Weapon.txt");
  CHECK(slot.GetAsset().GetUUID() == id);
  registry.DeleteDatabase(folder);
  CHECK(registry.GetAssetsByType(custom).empty());
  CHECK(registry.IsAssetTypeRegistered(custom));
  CHECK(slot.GetAsset().GetType() == custom);
}
