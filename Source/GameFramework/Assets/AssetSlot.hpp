//=========================================
/// \file    AssetSlot.hpp
/// \brief   Declares a typed asset selection.
//=========================================
#pragma once
#include <GameFramework_def.h>

#include <Assets/Asset.hpp>
#include <Files/FileStream.hpp>

namespace GameFramework
{

/// Selects a catalog entry of a specific type.
struct GAME_FRAMEWORK_API AssetSlot final
{
  /// Restricts the slot to an already registered category. Unknown slots reject all assets.
  explicit AssetSlot(AssetType type);
  /// Releases the slot selection.
  ~AssetSlot() noexcept;

public:
  /// Selects a matching UUID and preserves the selection on failure.
  void SetAsset(const Uuid & uuid);
  /// Selects a matching path and preserves the selection on failure.
  void SetAsset(const std::filesystem::path & path);
  /// Clears the selection.
  void ClearAsset();
  /// Returns an independent copy or an empty asset when cleared.
  Asset GetAsset() const;

public:
  /// Resolves a complete UUID and clears the slot for a null UUID.
  static size_t ReadBinary(IBinaryFileReader & stream, AssetSlot & slot);
  /// Writes the selected UUID or a null UUID for an empty slot.
  static void WriteBinary(IBinaryFileWriter & stream, const AssetSlot & slot);

private:
  AssetType m_assetType;
  Asset m_asset;
};

} // namespace GameFramework
