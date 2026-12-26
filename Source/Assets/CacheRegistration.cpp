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
// Leave a cache registered by an enclosing owner intact.
//
//--------------------------------------------
CacheRegistration::CacheRegistration()
{
  GameFramework::AssetCacheRegistry & registry = GameFramework::GetAssetCacheRegistry();
  if (!registry.Get<MaterialCache>())
  {
    registry.ConstructCache<MaterialCache>();
    m_ownsRegistration = true;
  }
}

//--------------------------------------------
//
// Remove only the cache registered by this scope.
//
//--------------------------------------------
CacheRegistration::~CacheRegistration() noexcept
{
  if (m_ownsRegistration)
  {
    GameFramework::GetAssetCacheRegistry().DestroyCache<MaterialCache>();
  }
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
