//=========================================
/// \file    CacheRegistration.cpp
/// \brief   Registers shared asset caches for the launcher's lifetime.
//=========================================
#include "CacheRegistration.hpp"

#include <Assets/AssetsRegistry.hpp>
#include <Materials/MaterialCache.hpp>
#include <Shaders/GLSLShaderCache.hpp>

namespace Assets
{
//--------------------------------------------
//
// Register the shared material and GLSL caches.
//
//--------------------------------------------
CacheRegistration::CacheRegistration()
{
  GameFramework::AssetCacheRegistry & registry = GameFramework::GetAssetCacheRegistry();
  registry.ConstructCache<MaterialCache>();
  try
  {
    registry.ConstructCache<GLSLShaderCache>();
  }
  catch (...)
  {
    registry.DestroyCache<MaterialCache>();
    throw;
  }
}

//--------------------------------------------
//
// Release the shared material and GLSL caches.
//
//--------------------------------------------
CacheRegistration::~CacheRegistration() noexcept
{
  GameFramework::GetAssetCacheRegistry().DestroyCache<GLSLShaderCache>();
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
