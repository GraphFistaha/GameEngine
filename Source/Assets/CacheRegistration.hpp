//=========================================
/// \file    CacheRegistration.hpp
/// \brief   Scoped registration of the asset caches shared by plugins.
//=========================================
#pragma once

#include <Assets_def.h>

namespace Assets
{
/// @brief The launcher's single registration scope for shared asset caches.
class ASSETS_API CacheRegistration final
{
public:
  /// @brief Registers the material and GLSL caches before the plugins load.
  CacheRegistration();
  /// @brief Removes the material and GLSL caches after plugin teardown.
  ~CacheRegistration() noexcept;
  /// @brief Registration ownership belongs to one scope.
  CacheRegistration(const CacheRegistration &) = delete;
  /// @brief Registration ownership cannot be reassigned.
  CacheRegistration & operator=(const CacheRegistration &) = delete;

  /// @brief Loads all materials from the currently mounted databases synchronously.
  void Preload() const;
};
} // namespace Assets
