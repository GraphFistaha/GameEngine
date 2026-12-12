//=========================================
/// \file ScopedCacheRegistration.hpp
/// \brief Owns registration of the shared asset caches.
//=========================================
#pragma once

#include <memory>

#include <assets_export.h>

namespace Assets
{
/// Installs shared caches for a host. Use on the asset registry's owning thread.
class ASSETS_EXPORT ScopedCacheRegistration final
{
public:
  /// Installs missing caches and rolls back its changes if initialization fails.
  ScopedCacheRegistration();

  /// Removes the caches installed by this scope that are still registered.
  ~ScopedCacheRegistration() noexcept;

  /// Registration has a single cleanup owner.
  ScopedCacheRegistration(const ScopedCacheRegistration &) = delete;
  /// Registration has a single cleanup owner.
  ScopedCacheRegistration & operator=(const ScopedCacheRegistration &) = delete;
  /// Registration stays with its original scope.
  ScopedCacheRegistration(ScopedCacheRegistration &&) = delete;
  /// Registration stays with its original scope.
  ScopedCacheRegistration & operator=(ScopedCacheRegistration &&) = delete;

private:
  struct CacheLifetime;
  std::weak_ptr<CacheLifetime> m_materialLifetime;
  std::weak_ptr<CacheLifetime> m_textureLifetime;
};
} // namespace Assets
