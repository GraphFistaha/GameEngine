//=========================================
/// \file    CacheRegistration.hpp
/// \brief   Scoped registration of the asset caches shared by plugins.
//=========================================
#pragma once

#include <Assets_def.h>

namespace Assets
{
/// @brief Keeps shared asset caches registered for the lifetime of the launcher plugins.
class ASSETS_API CacheRegistration final
{
public:
  /// @brief Registers the material cache unless another owner already registered it.
  CacheRegistration();
  /// @brief Removes only the cache registered by this instance.
  ~CacheRegistration() noexcept;
  /// @brief Registration ownership belongs to one scope.
  CacheRegistration(const CacheRegistration &) = delete;
  /// @brief Registration ownership cannot be reassigned.
  CacheRegistration & operator=(const CacheRegistration &) = delete;

  /// @brief Loads all materials from the currently mounted databases synchronously.
  void Preload() const;

private:
  bool m_ownsRegistration = false;
};
} // namespace Assets
