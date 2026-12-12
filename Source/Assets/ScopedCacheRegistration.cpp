//=========================================
/// \file ScopedCacheRegistration.cpp
/// \brief Registers shared material and texture caches for a host.
//=========================================
#include "ScopedCacheRegistration.hpp"

#include "MaterialAssetCache.hpp"
#include "TextureAssetCache.hpp"

namespace Assets
{
/// Tracks the exact cache installed by this scope, even if its address is reused.
struct ScopedCacheRegistration::CacheLifetime
{
};

ScopedCacheRegistration::ScopedCacheRegistration()
{
  GameFramework::AssetCacheRegistry & caches = GameFramework::GetAssetCacheRegistry();
  if (!caches.Get<GameFramework::IAssetCache, TextureAsset>())
  {
    auto lifetime = std::make_shared<CacheLifetime>();
    caches.ConstructCache<TextureAssetCache>();
    caches.Get<TextureAssetCache>()->m_registrationLifetime = lifetime;
    m_textureLifetime = lifetime;
  }

  try
  {
    if (!caches.Get<GameFramework::IAssetCache, MaterialAsset>())
    {
      auto lifetime = std::make_shared<CacheLifetime>();
      caches.ConstructCache<MaterialAssetCache>();
      caches.Get<MaterialAssetCache>()->m_registrationLifetime = lifetime;
      m_materialLifetime = lifetime;
    }
  }
  catch (...)
  {
    if (!m_textureLifetime.expired())
    {
      caches.DestroyCache<TextureAssetCache>();
    }
    throw;
  }
}

ScopedCacheRegistration::~ScopedCacheRegistration() noexcept
{
  GameFramework::AssetCacheRegistry & caches = GameFramework::GetAssetCacheRegistry();
  if (!m_materialLifetime.expired())
  {
    caches.DestroyCache<MaterialAssetCache>();
  }
  if (!m_textureLifetime.expired())
  {
    caches.DestroyCache<TextureAssetCache>();
  }
}
} // namespace Assets
