//=========================================
/// \file Test_ScopedCacheRegistration.cpp
/// \brief Verifies shared asset registration and the typed cache contract.
/// \author GraphFistaha
//=========================================
#include <filesystem>
#include <memory>
#include <stdexcept>

#include <Assets/Assets_def.h>
#include <Assets/MaterialAssetCache.hpp>
#include <Assets/ScopedCacheRegistration.hpp>
#include <Assets/TextureAssetCache.hpp>
#include <catch2/catch_test_macros.hpp>

#ifndef ASSETS_API
#error Assets_def.h must provide ASSETS_API to consumers.
#endif

#ifdef ASSETS_BUILD
#error ASSETS_BUILD must be private to the Assets library.
#endif

namespace
{
/// Provides readiness without a path reader.
struct MissingRead : GameFramework::IAssetData
{
  /// Reports a ready test asset.
  virtual bool IsReadyToUse() const noexcept override { return true; }
};

/// Provides a reader that needs an asset instance.
struct InstanceRead final : MissingRead
{
  /// Declares an instance reader for the concept check.
  std::shared_ptr<InstanceRead> Read(const std::filesystem::path & path);
};

/// Provides a static reader with the wrong ownership type.
struct WrongReadResult final : MissingRead
{
  /// Declares a reader with an incompatible result.
  static std::unique_ptr<WrongReadResult> Read(const std::filesystem::path & path);
};

/// Supplies the registry with a candidate data type.
template<typename Asset>
struct TestCache final : GameFramework::IAssetCache
{
  using CachedAsset = Asset;
};

template<typename Asset>
concept SupportsTypedCacheOperations = requires(GameFramework::IAssetCache & cache,
                                                GameFramework::AssetCacheRegistry & registry,
                                                const GameFramework::Asset * asset)
{
  cache.Load<Asset>(asset);
  cache.Get<Asset>(asset);
  registry.Get<GameFramework::IAssetCache, Asset>();
  registry.Get<TestCache<Asset>>();
  registry.ConstructCache<TestCache<Asset>>();
  registry.DestroyCache<TestCache<Asset>>();
};

static_assert(GameFramework::ReadableAsset<Assets::MaterialAsset>);
static_assert(GameFramework::ReadableAsset<Assets::TextureAsset>);
static_assert(SupportsTypedCacheOperations<Assets::MaterialAsset>);
static_assert(SupportsTypedCacheOperations<Assets::TextureAsset>);
static_assert(!GameFramework::ReadableAsset<MissingRead>);
static_assert(!GameFramework::ReadableAsset<InstanceRead>);
static_assert(!GameFramework::ReadableAsset<WrongReadResult>);
static_assert(!SupportsTypedCacheOperations<MissingRead>);
} // namespace

TEST_CASE("Shared asset caches are registered for the host scope", "[assets]")
{
  GameFramework::AssetCacheRegistry & caches = GameFramework::GetAssetCacheRegistry();
  REQUIRE(caches.Get<Assets::TextureAssetCache>() == nullptr);
  REQUIRE(caches.Get<Assets::MaterialAssetCache>() == nullptr);

  {
    Assets::ScopedCacheRegistration registration;
    const auto * textureCache = caches.Get<Assets::TextureAssetCache>();
    const auto * materialCache = caches.Get<Assets::MaterialAssetCache>();
    REQUIRE(textureCache != nullptr);
    REQUIRE(materialCache != nullptr);

    CHECK_THROWS_AS(Assets::ScopedCacheRegistration(), std::logic_error);
    CHECK(caches.Get<Assets::TextureAssetCache>() == textureCache);
    CHECK(caches.Get<Assets::MaterialAssetCache>() == materialCache);
  }

  CHECK(caches.Get<Assets::TextureAssetCache>() == nullptr);
  CHECK(caches.Get<Assets::MaterialAssetCache>() == nullptr);
}

TEST_CASE("An occupied material slot prevents shared cache registration", "[assets]")
{
  GameFramework::AssetCacheRegistry & caches = GameFramework::GetAssetCacheRegistry();
  REQUIRE(caches.Get<Assets::TextureAssetCache>() == nullptr);
  REQUIRE(caches.Get<Assets::MaterialAssetCache>() == nullptr);

  caches.ConstructCache<Assets::MaterialAssetCache>();
  const auto * materialCache = caches.Get<Assets::MaterialAssetCache>();
  CHECK_THROWS_AS(Assets::ScopedCacheRegistration(), std::logic_error);
  CHECK(caches.Get<Assets::MaterialAssetCache>() == materialCache);
  CHECK(caches.Get<Assets::TextureAssetCache>() == nullptr);
  if (caches.Get<Assets::MaterialAssetCache>())
  {
    caches.DestroyCache<Assets::MaterialAssetCache>();
  }
}
