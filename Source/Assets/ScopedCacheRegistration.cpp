//=========================================
/// \file ScopedCacheRegistration.cpp
/// \brief Registers shared material and texture caches for a host.
//=========================================
#include "ScopedCacheRegistration.hpp"

#include <stdexcept>

#include "MaterialAssetCache.hpp"
#include "TextureAssetCache.hpp"

namespace Assets
{
ScopedCacheRegistration::ScopedCacheRegistration()
{
  GameFramework::AssetCacheRegistry & caches = GameFramework::GetAssetCacheRegistry();
  if (caches.Get<GameFramework::IAssetCache, TextureAsset>() ||
      caches.Get<GameFramework::IAssetCache, MaterialAsset>())
  {
    throw std::logic_error("Shared asset caches are already registered");
  }

  caches.ConstructCache<TextureAssetCache>();
  try
  {
    caches.ConstructCache<MaterialAssetCache>();
  }
  catch (...)
  {
    caches.DestroyCache<TextureAssetCache>();
    throw;
  }
}

ScopedCacheRegistration::~ScopedCacheRegistration() noexcept
{
  GameFramework::AssetCacheRegistry & caches = GameFramework::GetAssetCacheRegistry();
  caches.DestroyCache<MaterialAssetCache>();
  caches.DestroyCache<TextureAssetCache>();
}
} // namespace Assets
