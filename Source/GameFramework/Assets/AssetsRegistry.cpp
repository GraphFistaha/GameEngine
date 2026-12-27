//=========================================
/// \file    AssetsRegistry.cpp
/// \brief   Indexes assets loaded from mounted manifests.
//=========================================
#include "AssetsRegistry.hpp"

#include <algorithm>
#include <cassert>
#include <deque>
#include <optional>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

#include <Assets/Asset.hpp>
#include <Assets/Utils.hpp>
#include <Files/FileManager.hpp>
#include <Files/FileStream.hpp>
#include <GameFramework.hpp>
#include <Utility/StringUtils.hpp>

namespace GameFramework
{

/// Owns catalog entries and maintains their lookup indexes.
struct AssetsRegistryImpl : public AssetsRegistry
{
  /// Creates an empty registry.
  AssetsRegistryImpl() = default;
  /// Releases the loaded databases.
  virtual ~AssetsRegistryImpl() override = default;

  /// Removes a database from all lookup indexes.
  virtual void DeleteDatabase(const std::filesystem::path & path) override;

  /// Loads the manifest and mounts its directory.
  virtual void LoadDatabase(const std::filesystem::path & path) override;

  /// Borrows the matching entry or returns null.
  virtual const Asset * GetAsset(const Uuid & uuid) const override;

  /// Borrows the latest matching entry or returns null.
  virtual const Asset * GetAsset(const std::filesystem::path & path) const override;

  /// Borrows entries of one type until the registry changes.
  virtual const std::vector<const Asset *> & GetAssetsByType(
    AssetType type) const & noexcept override;

private:
  using AssetsContainer = std::vector<Asset>;
  using AssetPtrStack = std::deque<Asset *>;
  std::unordered_map<std::filesystem::path, AssetsContainer> m_assetsModules;
  std::unordered_map<Uuid, Asset *> m_assetsByUuids;
  std::unordered_map<std::filesystem::path, AssetPtrStack> m_assetsByPath;
  std::unordered_map<AssetType, std::vector<const Asset *>> m_assetsByType;
};

//--------------------------------------------
//
// Removes a database from all lookup indexes.
//
//--------------------------------------------
void AssetsRegistryImpl::DeleteDatabase(const std::filesystem::path & directory)
{
  auto modulePath = std::filesystem::canonical(directory);
  auto it = m_assetsModules.find(modulePath);
  if (it == m_assetsModules.end())
  {
    Log(LogMessageType::Error, "Assets module - ", modulePath, "is not uploaded yet");
    return;
  }

  for (auto && asset : it->second)
  {
    m_assetsByUuids.erase(asset.GetUUID());
    auto it2 = m_assetsByPath.find(asset.GetPath());
    if (it2 == m_assetsByPath.end())
    {
      throw std::runtime_error("Asset couldn't be found by path");
    }
    std::erase(it2->second, &asset);
    if (it2->second.empty())
    {
      m_assetsByPath.erase(it2);
    }
    std::erase(m_assetsByType.at(asset.GetType()), &asset);
  }
  m_assetsModules.erase(it);
}

//--------------------------------------------
//
// Loads the manifest and mounts its directory.
//
//--------------------------------------------
void AssetsRegistryImpl::LoadDatabase(const std::filesystem::path & path)
{
  bool res = false;
  std::filesystem::path modulePath = std::filesystem::canonical(path);
  std::filesystem::path moduleFilename = modulePath / s_assetsModuleFilename;
  auto [it, inserted] = m_assetsModules.insert({modulePath, {}});
  if (!inserted)
  {
    Log(LogMessageType::Error, "Assets module - ", modulePath, " - is already uploaded");
    return;
  }

  if (std::filesystem::is_regular_file(moduleFilename))
  {
    TextFileReaderUPtr reader = OpenTextFileRead(moduleFilename);
    AssetsContainer assets;

    std::wstring header;
    reader->ReadLine(header);

    std::wstring line;
    while (size_t readSymbols = reader->ReadLine(line))
    {
      std::wstring_view v{line};
      std::vector<std::wstring_view> data = Utils::Split(v, L';');
      std::optional<Uuid> uuid = Uuid::MakeFromString(data[0]);
      AssetType type = details::StringToAssetType(data[1]);
      std::filesystem::path asssetPath = data[2];

      if (uuid.has_value() && type != AssetType::Unknown)
      {
        assets.emplace_back(type, *uuid, asssetPath);
      }
      else
      {
        Log(LogMessageType::Warning, "unknown asset - ", line);
      }

      line.clear();
    }
    it->second = std::move(assets);
    res = true;
  }
  else
  {
    Log(LogMessageType::Error, L"Couldn't find ", s_assetsModuleFilename, L"in asset's folder - ",
        path);
  }

  // Index entries only after the owning vector has reached its final location.
  if (res)
  {
    GetFileManager().Mount("/", CreateDirectoryMountPoint(modulePath));
    for (auto && asset : it->second)
    {
      m_assetsByUuids.insert({asset.GetUUID(), &asset});
      {
        auto [it2, _] = m_assetsByPath.insert({asset.GetPath(), {}});
        it2->second.push_back(&asset);
      }
      {
        auto [it2, _] = m_assetsByType.insert({asset.GetType(), {}});
        it2->second.push_back(&asset);
      }
    }
  }
}

//--------------------------------------------
//
// Borrows the matching entry or returns null.
//
//--------------------------------------------
const Asset * AssetsRegistryImpl::GetAsset(const Uuid & uuid) const
{
  auto it = m_assetsByUuids.find(uuid);
  if (it == m_assetsByUuids.end())
  {
    return nullptr;
  }

  return it->second;
}

//--------------------------------------------
//
// Borrows the latest matching entry or returns null.
//
//--------------------------------------------
const Asset * AssetsRegistryImpl::GetAsset(const std::filesystem::path & path) const
{
  auto it = m_assetsByPath.find(path);
  if (it == m_assetsByPath.end())
  {
    return nullptr;
  }
  assert(!it->second.empty());
  return it->second.empty() ? nullptr : it->second.back();
}

//--------------------------------------------
//
// Borrows entries of one type until the registry changes.
//
//--------------------------------------------
const std::vector<const Asset *> & AssetsRegistryImpl::GetAssetsByType(
  AssetType type) const & noexcept
{
  static const std::vector<const Asset *> s_emptyVec;
  auto it = m_assetsByType.find(type);
  return it == m_assetsByType.end() ? s_emptyVec : it->second;
}

} // namespace GameFramework

namespace GameFramework
{

//--------------------------------------------
//
// Returns the process-wide asset registry.
//
//--------------------------------------------
GAME_FRAMEWORK_API AssetsRegistry & GetAssetsRegistry()
{
  static AssetsRegistryImpl s_instance;
  return s_instance;
}


} // namespace GameFramework
