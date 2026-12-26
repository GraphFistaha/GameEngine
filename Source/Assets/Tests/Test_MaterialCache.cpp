//=========================================
/// \file Test_MaterialCache.cpp
/// \brief Checks shared material caching, registration and ownership.
//=========================================
#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <memory>

#include <Assets.hpp>
#include <Assets/AssetsRegistry.hpp>

namespace
{
using namespace Assets;
using namespace GameFramework;

//--------------------------------------------
//
// Preloads materials and retains one shared object per UUID.
//
// 1. Register a material cache before mounting a database with a valid and missing material.
// 2. Expect safe cache misses for null, wrong-type and unloaded inputs.
// 3. Preload through nested registrations. Check identity across typed, generic and UUID-based requests.
// 4. Register another database after preload and load its material on demand.
// 5. Remove the extra database and preload. Expect no stale type, path or UUID entries.
// 6. Leave registration scope. Expect no registered cache and only externally held data to survive.
//
//--------------------------------------------
TEST_CASE("Material cache registration bounds ownership and shares preloaded data", "[MaterialCache]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Preload";
  const std::filesystem::path extra = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Extra";
  std::filesystem::create_directories(root);
  std::filesystem::create_directories(extra);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Shared.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Shared.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Missing.mat\n";
  std::ofstream(extra / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Extra.mat\n";
  std::ofstream(root / "Shared.mat") << R"({"fragmentShader":"Shared.frag"})";
  std::ofstream(extra / "Extra.mat") << R"({"fragmentShader":"Shared.frag"})";

  AssetCacheRegistry & caches = GetAssetCacheRegistry();
  REQUIRE_FALSE(caches.Get<MaterialCache>());
  std::shared_ptr<Material> held;
  std::weak_ptr<Material> unheld;
  {
    CacheRegistration registration;
    MaterialCache * cache = caches.Get<MaterialCache>();
    REQUIRE(cache);
    IAssetCache * generic = caches.Get<IAssetCache, Material>();
    REQUIRE(generic == cache);
    GetAssetsRegistry().LoadDatabase(root);
    const Asset * source = GetAssetsRegistry().GetAsset("Shared.mat");
    const Asset * shader = GetAssetsRegistry().GetAsset("Shared.frag");
    const Asset * missing = GetAssetsRegistry().GetAsset("Missing.mat");
    REQUIRE(source);
    REQUIRE(shader);
    REQUIRE(missing);
    CHECK_FALSE(cache->Get<Material>(nullptr));
    CHECK_FALSE(cache->Load<Material>(nullptr));
    CHECK_FALSE(cache->Get<Material>(shader));
    CHECK_FALSE(cache->Load<Material>(shader));
    CHECK_FALSE(cache->Get<Material>(source));

    {
      CacheRegistration nested;
      REQUIRE(caches.Get<MaterialCache>() == cache);
      nested.Preload();
    }
    REQUIRE(caches.Get<MaterialCache>() == cache);
    held = cache->Get<Material>(source);
    REQUIRE(held);
    CHECK(held->GetFragmentShader() == "Shared.frag");
    registration.Preload();
    CHECK(generic->Load<Material>(source) == held);
    const Asset sameId(AssetType::Material, source->GetUUID(), source->GetPath());
    CHECK(cache->Get<Material>(&sameId) == held);
    CHECK_FALSE(cache->Load<Material>(missing));
    CHECK_FALSE(cache->Get<Material>(missing));

    const size_t count = GetAssetsRegistry().GetAssetsByType(AssetType::Material).size();
    GetAssetsRegistry().LoadDatabase(extra);
    REQUIRE(GetAssetsRegistry().GetAssetsByType(AssetType::Material).size() == count + 1);
    const Asset * late = GetAssetsRegistry().GetAsset("Extra.mat");
    REQUIRE(late);
    CHECK_FALSE(cache->Get<Material>(late));
    unheld = cache->Load<Material>(late);
    REQUIRE_FALSE(unheld.expired());
    CHECK(unheld.lock() != held);
    CHECK(cache->Get<Material>(late) == unheld.lock());
    const Uuid lateId = late->GetUUID();
    GetAssetsRegistry().DeleteDatabase(extra);
    REQUIRE(GetAssetsRegistry().GetAssetsByType(AssetType::Material).size() == count);
    CHECK_FALSE(GetAssetsRegistry().GetAsset("Extra.mat"));
    CHECK_FALSE(GetAssetsRegistry().GetAsset(lateId));
    registration.Preload();
    CHECK(cache->Get<Material>(source) == held);
  }
  CHECK_FALSE(caches.Get<MaterialCache>());
  CHECK(unheld.expired());
  CHECK(held->GetFragmentShader() == "Shared.frag");
}
} // namespace
