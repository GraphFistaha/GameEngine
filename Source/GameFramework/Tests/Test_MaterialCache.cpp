//=========================================
/// \file Test_MaterialCache.cpp
/// \brief Checks shared material caching, registration and ownership.
//=========================================
#include <filesystem>
#include <fstream>
#include <memory>

#include <Render/Materials/MaterialCache.hpp>
#include <Render/Materials/MaterialCacheRegistration.hpp>
#include <Assets/AssetsRegistry.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Game/Async.hpp>

namespace
{
using namespace GameFramework;

//--------------------------------------------
//
// Preloads materials and retains one shared object per UUID.
//
// 1. Register a material cache before mounting a database with a valid and missing material.
// 2. Expect safe cache misses for null, wrong-type and unloaded inputs.
// 3. Preload synchronously. Check identity across typed, generic and UUID-based requests.
// 4. Register another database after preload and load its material explicitly in synchronous mode.
// 5. Remove the extra database and preload. Expect no stale type, path or UUID entries.
// 6. Leave registration scope. Expect no registered cache and only externally held data to survive.
//
//--------------------------------------------
TEST_CASE("Material cache registration bounds ownership and shares preloaded data",
          "[MaterialCache]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Preload";
  const std::filesystem::path extra = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Extra";
  std::filesystem::create_directories(root);
  std::filesystem::create_directories(extra);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Shared.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Shared.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;PreloadMissing.mat\n";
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
    MaterialCacheRegistration registration;
    MaterialCache * cache = caches.Get<MaterialCache>();
    REQUIRE(cache);
    IAssetCache * generic = caches.Get<IAssetCache, Material>();
    REQUIRE(generic == cache);
    GetAssetsRegistry().LoadDatabase(root);
    const Asset source = GetAssetsRegistry().GetAsset("Shared.mat");
    const Asset shader = GetAssetsRegistry().GetAsset("Shared.frag");
    const Asset missing = GetAssetsRegistry().GetAsset("PreloadMissing.mat");
    REQUIRE(source);
    REQUIRE(shader);
    REQUIRE(missing);
    CHECK_FALSE(cache->Get<Material>(nullptr));
    CHECK_FALSE(cache->Load<Material>(nullptr));
    CHECK_FALSE(cache->Get<Material>(&shader));
    CHECK_FALSE(cache->Load<Material>(&shader));
    CHECK_FALSE(cache->Get<Material>(&source));

    registration.Preload();
    held = cache->Get<Material>(&source);
    REQUIRE(held);
    CHECK(held->GetFragmentShader().GetPath() == "Shared.frag");
    registration.Preload();
    CHECK(generic->Load<Material>(&source) == held);
    const Asset sameId(AssetTypes::Material, source.GetUUID(), source.GetPath());
    CHECK(cache->Get<Material>(&sameId) == held);
    CHECK_FALSE(cache->Load<Material>(&missing));
    CHECK_FALSE(cache->Get<Material>(&missing));

    const size_t count = GetAssetsRegistry().GetAssetsByType(AssetTypes::Material).size();
    GetAssetsRegistry().LoadDatabase(extra);
    REQUIRE(GetAssetsRegistry().GetAssetsByType(AssetTypes::Material).size() == count + 1);
    const Asset late = GetAssetsRegistry().GetAsset("Extra.mat");
    REQUIRE(late);
    CHECK_FALSE(cache->Get<Material>(&late));
    unheld = cache->Load<Material>(&late, false /*async*/);
    REQUIRE_FALSE(unheld.expired());
    CHECK(unheld.lock() != held);
    CHECK(cache->Get<Material>(&late) == unheld.lock());
    const Uuid lateId = late.GetUUID();
    GetAssetsRegistry().DeleteDatabase(extra);
    REQUIRE(GetAssetsRegistry().GetAssetsByType(AssetTypes::Material).size() == count);
    CHECK_FALSE(GetAssetsRegistry().GetAsset("Extra.mat"));
    CHECK_FALSE(GetAssetsRegistry().GetAsset(lateId));
    registration.Preload();
    CHECK(cache->Get<Material>(&source) == held);
  }
  CHECK_FALSE(caches.Get<MaterialCache>());
  GetAssetsRegistry().DeleteDatabase(root);
  CHECK(unheld.expired());
  CHECK(held->GetFragmentShader().GetPath() == "Shared.frag");
}

//--------------------------------------------
//
// Defers reads until task execution and publishes one complete object per material.
//
// 1. Register Deferred.mat and its shader. Let the first lookup expire before the next request.
// 2. Queue a file corruption between those requests. Expect null before draining and a valid
//    result afterward, proving the second request did not replace the first result.
// 3. In a fresh cache, complete a pending request synchronously. Drain after corrupting the
//    file and expect the original object to survive without replacement.
// 4. In another cache, drain an invalid read. Repair the file and expect failure to persist.
// 5. Destroy a registered cache with a pending read. Drain with a new cache registered and
//    expect no stale publication. Verify the replacement can read the repaired file.
// 6. Queue an empty material path and drain without throwing. Expect no published data.
//
//--------------------------------------------
TEST_CASE("Deferred material requests publish once and respect cache lifetime", "[MaterialCache]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Deferred";
  std::filesystem::create_directories(root);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Deferred.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Deferred.mat\n";
  const std::filesystem::path path = root / "Deferred.mat";
  const char * valid = R"({"fragmentShader":"Deferred.frag"})";
  std::ofstream(path) << valid;
  GetAssetsRegistry().LoadDatabase(root);
  const Asset asset = GetAssetsRegistry().GetAsset("Deferred.mat");
  REQUIRE(asset);
  AsyncJobWorker & worker = GetAsyncWorker();
  {
    MaterialCache cache;
    {
      const Asset temporary = GetAssetsRegistry().GetAsset("Deferred.mat");
      REQUIRE(temporary);
      CHECK_FALSE(cache.Load<Material>(&temporary));
    }
    CHECK_FALSE(cache.Get<Material>(&asset));
    worker.ScheduleTask([path] { std::ofstream(path) << "{}"; });
    CHECK_FALSE(cache.Load<Material>(&asset, true /*async*/));
    CHECK_FALSE(cache.Get<Material>(&asset));
    worker.DoTasks();
    const std::shared_ptr<Material> first = cache.Get<Material>(&asset);
    REQUIRE(first);
    CHECK(first->GetFragmentShader().GetPath() == "Deferred.frag");
    CHECK(cache.Load<Material>(&asset) == first);
  }
  std::ofstream(path) << valid;
  {
    MaterialCache cache;
    CHECK_FALSE(cache.Load<Material>(&asset));
    const std::shared_ptr<Material> immediate = cache.Load<Material>(&asset, false /*async*/);
    REQUIRE(immediate);
    CHECK(cache.Get<Material>(&asset) == immediate);
    std::ofstream(path) << "{}";
    worker.DoTasks();
    CHECK(cache.Get<Material>(&asset) == immediate);
  }
  {
    MaterialCache cache;
    CHECK_FALSE(cache.Load<Material>(&asset));
    worker.DoTasks();
    CHECK_FALSE(cache.Get<Material>(&asset));
    std::ofstream(path) << valid;
    CHECK_FALSE(cache.Load<Material>(&asset, false /*async*/));
    CHECK_FALSE(cache.Load<Material>(&asset));
    worker.DoTasks();
    CHECK_FALSE(cache.Get<Material>(&asset));
  }
  {
    MaterialCacheRegistration registration;
    MaterialCache * cache = GetAssetCacheRegistry().Get<MaterialCache>();
    REQUIRE(cache);
    CHECK_FALSE(cache->Load<Material>(&asset));
  }
  MaterialCacheRegistration replacement;
  MaterialCache * cache = GetAssetCacheRegistry().Get<MaterialCache>();
  REQUIRE(cache);
  worker.DoTasks();
  CHECK_FALSE(cache->Get<Material>(&asset));
  const std::shared_ptr<Material> repaired = cache->Load<Material>(&asset, false /*async*/);
  REQUIRE(repaired);
  CHECK(repaired->GetFragmentShader().GetPath() == "Deferred.frag");

  const Asset emptyPath(AssetTypes::Material, Uuid::MakeRandomUuid(), {});
  CHECK_FALSE(cache->Load<Material>(&emptyPath, true /*async*/));
  REQUIRE_NOTHROW(worker.DoTasks());
  CHECK_FALSE(cache->Get<Material>(&emptyPath));
  GetAssetsRegistry().DeleteDatabase(root);
}
} // namespace
