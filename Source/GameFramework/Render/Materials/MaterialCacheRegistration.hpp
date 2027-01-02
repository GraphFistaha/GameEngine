//=========================================
/// \file    MaterialCacheRegistration.hpp
/// \brief   Scoped registration of the material cache shared by plugins.
//=========================================
#pragma once

#include <GameFramework_def.h>

namespace GameFramework
{
/// @brief The launcher's single registration scope for shared material cache.
class GAME_FRAMEWORK_API MaterialCacheRegistration final
{
public:
  /// @brief Registers the material cache before the plugins load.
  MaterialCacheRegistration();
  /// @brief Removes the material cache after plugin teardown.
  ~MaterialCacheRegistration() noexcept;
  /// @brief Registration ownership belongs to one scope.
  MaterialCacheRegistration(const MaterialCacheRegistration &) = delete;
  /// @brief Registration ownership cannot be reassigned.
  MaterialCacheRegistration & operator=(const MaterialCacheRegistration &) = delete;

  /// @brief Loads all materials from the currently mounted databases synchronously.
  void Preload() const;
};
} // namespace GameFramework
