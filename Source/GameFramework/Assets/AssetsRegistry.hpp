//=========================================
/// \file    AssetsRegistry.hpp
/// \brief   Declares database management and asset lookups.
//=========================================
#pragma once
#include <GameFramework_def.h>

#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

#include <Assets/Asset.hpp>
#include <Utility/Uuid.hpp>

namespace GameFramework
{

static constexpr std::wstring_view s_assetsModuleFilename = L".assetList";

/// Indexes asset metadata by UUID, path and type.
struct AssetsRegistry
{
  /// Releases the catalog.
  virtual ~AssetsRegistry() = default;

  /// Registers a nonempty category on the launcher thread for the framework lifetime.
  /// Repeated registrations succeed. The name Unknown is reserved.
  virtual bool RegisterAssetType(AssetType type) = 0;
  /// Checks whether a name has been registered as a category.
  virtual bool IsAssetTypeRegistered(AssetType type) const noexcept = 0;
  /// Returns Unknown for names outside the registered categories.
  virtual AssetType GetAssetType(std::string_view name) const noexcept = 0;

  /// Removes a database from all lookup indexes.
  virtual void DeleteDatabase(const std::filesystem::path & folder) = 0;

  /// Loads the manifest and mounts its directory.
  virtual void LoadDatabase(const std::filesystem::path & folder) = 0;

  /// Returns a copy of the matching entry or an empty asset.
  virtual Asset GetAsset(const Uuid & uuid) const = 0;

  /// Returns a copy of the latest matching entry or an empty asset.
  virtual Asset GetAsset(const std::filesystem::path & path) const = 0;

  /// Borrows entries of one type until the registry changes.
  virtual const std::vector<const Asset *> & GetAssetsByType(AssetType type) const & noexcept = 0;
};

using AssetsRegisryUPtr = std::unique_ptr<AssetsRegistry>;

/// Returns the shared asset registry.
GAME_FRAMEWORK_API AssetsRegistry & GetAssetsRegistry();

} // namespace GameFramework
