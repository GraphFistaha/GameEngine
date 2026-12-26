//=========================================
/// \file    CacheRegistration.cpp
/// \brief   Registers shared asset caches for the launcher's lifetime.
//=========================================
#include "CacheRegistration.hpp"

#include <Assets/AssetsRegistry.hpp>
#include <Materials/MaterialCache.hpp>

namespace Assets
{
//--------------------------------------------
//
// Register the shared material cache.
//
//--------------------------------------------
CacheRegistration::CacheRegistration()
{
  GameFramework::GetAssetCacheRegistry().ConstructCache<MaterialCache>();
}

//--------------------------------------------
//
// Release the shared material cache.
//
//--------------------------------------------
CacheRegistration::~CacheRegistration() noexcept
{
  GameFramework::GetAssetCacheRegistry().DestroyCache<MaterialCache>();
}

//--------------------------------------------
//
// Populate the cache from all material entries available at this point.
//
//--------------------------------------------
void CacheRegistration::Preload() const
{
  MaterialCache * cache = GameFramework::GetAssetCacheRegistry().Get<MaterialCache>();
  const GameFramework::AssetsRegistry & assets = GameFramework::GetAssetsRegistry();
  for (const GameFramework::Asset * asset :
       assets.GetAssetsByType(GameFramework::AssetType::Material))
  {
    cache->Load<Material>(asset, false /*async*/);
  }
}
} // namespace Assets
