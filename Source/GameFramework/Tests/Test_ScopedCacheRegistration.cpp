//=========================================
/// \file Test_ScopedCacheRegistration.cpp
/// \brief Verifies ownership of shared asset cache registrations.
//=========================================
#include <optional>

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

    {
      Assets::ScopedCacheRegistration overlappingRegistration;
      CHECK(caches.Get<Assets::TextureAssetCache>() == textureCache);
      CHECK(caches.Get<Assets::MaterialAssetCache>() == materialCache);
    }

    CHECK(caches.Get<Assets::TextureAssetCache>() == textureCache);
    CHECK(caches.Get<Assets::MaterialAssetCache>() == materialCache);
  }

  CHECK(caches.Get<Assets::TextureAssetCache>() == nullptr);
  CHECK(caches.Get<Assets::MaterialAssetCache>() == nullptr);
}

TEST_CASE("Shared asset cache cleanup preserves a replacement", "[assets]")
{
  GameFramework::AssetCacheRegistry & caches = GameFramework::GetAssetCacheRegistry();
  std::optional<Assets::ScopedCacheRegistration> replacement;
  {
    Assets::ScopedCacheRegistration original;
    REQUIRE(caches.Get<Assets::TextureAssetCache>() != nullptr);
    caches.DestroyCache<Assets::TextureAssetCache>();

    replacement.emplace();
    REQUIRE(caches.Get<Assets::TextureAssetCache>() != nullptr);
  }

  CHECK(caches.Get<Assets::TextureAssetCache>() != nullptr);
  CHECK(caches.Get<Assets::MaterialAssetCache>() == nullptr);
  replacement.reset();
  CHECK(caches.Get<Assets::TextureAssetCache>() == nullptr);
}
