//=========================================
/// \file ScopedCacheRegistration.hpp
/// \brief Owns registration of the shared asset caches.
//=========================================
#pragma once

#include <Assets/Assets_def.h>

namespace Assets
{
/// Owns the shared cache registrations exclusively on the asset registry's owning thread.
class ASSETS_API ScopedCacheRegistration final
{
public:
  /// Installs both caches, rejecting occupied slots and rolling back on failure.
  ScopedCacheRegistration();

  /// Removes both shared caches.
  ~ScopedCacheRegistration() noexcept;

  /// Registration has a single cleanup owner.
  ScopedCacheRegistration(const ScopedCacheRegistration &) = delete;
  /// Registration has a single cleanup owner.
  ScopedCacheRegistration & operator=(const ScopedCacheRegistration &) = delete;
  /// Registration stays with its original scope.
  ScopedCacheRegistration(ScopedCacheRegistration &&) = delete;
  /// Registration stays with its original scope.
  ScopedCacheRegistration & operator=(ScopedCacheRegistration &&) = delete;
};
} // namespace Assets
