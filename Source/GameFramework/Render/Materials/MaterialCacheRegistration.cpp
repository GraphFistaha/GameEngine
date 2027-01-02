//=========================================
/// \file    MaterialCacheRegistration.cpp
/// \brief   Registers shared material cache for the launcher's lifetime.
//=========================================
#include "MaterialCacheRegistration.hpp"

#include <Assets/AssetsRegistry.hpp>
#include <Render/Materials/MaterialCache.hpp>

namespace GameFramework
{
//--------------------------------------------
//
// Register the shared material cache.
//
//--------------------------------------------
MaterialCacheRegistration::MaterialCacheRegistration()
{
  AssetCacheRegistry & registry = GetAssetCacheRegistry();
  registry.ConstructCache<MaterialCache>();
}

//--------------------------------------------
//
// Release the shared material cache.
//
//--------------------------------------------
MaterialCacheRegistration::~MaterialCacheRegistration() noexcept
{
  GetAssetCacheRegistry().DestroyCache<MaterialCache>();
}

//--------------------------------------------
//
// Populate the cache from all material entries available at this point.
//
//--------------------------------------------
void MaterialCacheRegistration::Preload() const
{
  MaterialCache * cache = GetAssetCacheRegistry().Get<MaterialCache>();
  const AssetsRegistry & assets = GetAssetsRegistry();
  for (const Asset * asset : assets.GetAssetsByType(AssetTypes::Material))
  {
    cache->Load<Material>(asset, false /*async*/);
  }
}
} // namespace GameFramework
