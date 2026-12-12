//=========================================
/// \file Test_ScopedCacheRegistration.cpp
/// \brief Verifies exclusive ownership of shared asset caches.
//=========================================
#include <stdexcept>

#include <Assets/MaterialAssetCache.hpp>
#include <Assets/ScopedCacheRegistration.hpp>
#include <Assets/TextureAssetCache.hpp>
#include <catch2/catch_test_macros.hpp>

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
