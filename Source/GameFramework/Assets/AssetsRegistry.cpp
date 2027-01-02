//=========================================
/// \file    AssetsRegistry.cpp
/// \brief   Indexes assets loaded from mounted manifests.
//=========================================
#include "AssetsRegistry.hpp"

#include <algorithm>
#include <climits>
#include <cwchar>
#include <deque>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include <Assets/Asset.hpp>
#include <Files/FileManager.hpp>
#include <Files/FileStream.hpp>
#include <Files/MountPoint.hpp>
#include <GameFramework.hpp>
#include <Utility/StringUtils.hpp>

namespace GameFramework
{

/// Owns catalog entries and maintains their lookup indexes.
struct AssetsRegistryImpl : public AssetsRegistry
{
  /// Registers the framework categories before any database can load.
  AssetsRegistryImpl();
  /// Accepts repeated registrations of the same name.
  virtual bool RegisterAssetType(AssetType type) override;
  /// Checks category membership independently of interning.
  virtual bool IsAssetTypeRegistered(AssetType type) const noexcept override;
  /// Resolves a manifest name without interning unknown text.
  virtual AssetType GetAssetType(std::string_view name) const noexcept override;
  /// Releases the loaded databases.
  virtual ~AssetsRegistryImpl() override = default;

  /// Removes a database from all lookup indexes.
  virtual void DeleteDatabase(const std::filesystem::path & path) override;

  /// Loads the manifest and mounts its directory.
  virtual void LoadDatabase(const std::filesystem::path & path) override;

  /// Returns a copy of the matching entry or an empty asset.
  virtual Asset GetAsset(const Uuid & uuid) const override;

  /// Returns a copy of the latest matching entry or an empty asset.
  virtual Asset GetAsset(const std::filesystem::path & path) const override;

  /// Borrows entries of one type until the registry changes.
  virtual const std::vector<const Asset *> & GetAssetsByType(
    AssetType type) const & noexcept override;

private:
  // The intern pool owns the keys for the lifetime of the registry.
  std::unordered_map<std::string_view, AssetType> m_registeredTypes;
  using AssetsContainer = std::vector<Asset>;
  using AssetPtrStack = std::deque<Asset *>;
  std::unordered_map<std::filesystem::path, AssetsContainer> m_assetsModules;
  std::unordered_map<Uuid, Asset *> m_assetsByUuids;
  std::unordered_map<std::filesystem::path, AssetPtrStack> m_assetsByPath;
  std::unordered_map<AssetType, std::vector<const Asset *>> m_assetsByType;
};

//--------------------------------------------
//
// Make shared categories available before loading game or renderer manifests.
//
//--------------------------------------------
AssetsRegistryImpl::AssetsRegistryImpl()
{
  RegisterAssetType(AssetTypes::Text);
  RegisterAssetType(AssetTypes::Config);
  RegisterAssetType(AssetTypes::Picture);
  RegisterAssetType(AssetTypes::Audio);
  RegisterAssetType(AssetTypes::ShaderSource);
  RegisterAssetType(AssetTypes::ShaderBinary);
  RegisterAssetType(AssetTypes::ShaderInclude);
  RegisterAssetType(AssetTypes::Material);
}

//--------------------------------------------
//
// Keep repeated registrations valid across plugin reloads.
//
//--------------------------------------------
bool AssetsRegistryImpl::RegisterAssetType(AssetType type)
{
  const std::string_view name = type.GetString();
  if (name.empty() || name == "Unknown")
  {
    return false;
  }
  m_registeredTypes.try_emplace(name, type);
  return true;
}

//--------------------------------------------
//
// Check whether an interned identifier is an asset category.
//
//--------------------------------------------
bool AssetsRegistryImpl::IsAssetTypeRegistered(AssetType type) const noexcept
{
  return type && m_registeredTypes.contains(type.GetString());
}

//--------------------------------------------
//
// Resolve only explicitly registered names.
//
//--------------------------------------------
AssetType AssetsRegistryImpl::GetAssetType(std::string_view name) const noexcept
{
  const auto found = m_registeredTypes.find(name);
  return found == m_registeredTypes.end() ? AssetTypes::Unknown : found->second;
}

namespace
{
//--------------------------------------------
//
// Convert the wide manifest field using the text reader's native encoding.
//
//--------------------------------------------
std::string CategoryName(std::wstring_view field)
{
  std::mbstate_t state{};
  std::string name;
  for (const wchar_t character : field)
  {
    char bytes[MB_LEN_MAX];
    const std::size_t count = std::wcrtomb(bytes, character, &state);
    if (count == static_cast<std::size_t>(-1))
    {
      return {};
    }
    name.append(bytes, count);
  }
  return name;
}
} // namespace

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
    while (reader->ReadLine(line))
    {
      std::wstring_view v{line};
      std::vector<std::wstring_view> data = Utils::Split(v, L';');
      if (data.size() != 3)
      {
        Log(LogMessageType::Warning, "Malformed asset in ", moduleFilename, ": ", line);
      }
      else
      {
        const std::optional<Uuid> uuid = Uuid::MakeFromString(data[0]);
        const AssetType type = GetAssetType(CategoryName(data[1]));
        if (!type)
        {
          Log(LogMessageType::Warning, "Unregistered asset type in ", moduleFilename, ": ", line);
        }
        else if (!uuid)
        {
          Log(LogMessageType::Warning, "Invalid asset UUID in ", moduleFilename, ": ", line);
        }
        else
        {
          assets.emplace_back(type, *uuid, std::filesystem::path(data[2]));
        }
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
// Returns a copy of the matching entry or an empty asset.
//
//--------------------------------------------
Asset AssetsRegistryImpl::GetAsset(const Uuid & uuid) const
{
  const auto it = m_assetsByUuids.find(uuid);
  return it == m_assetsByUuids.end() ? Asset{} : *it->second;
}

//--------------------------------------------
//
// Returns a copy of the latest matching entry or an empty asset.
//
//--------------------------------------------
Asset AssetsRegistryImpl::GetAsset(const std::filesystem::path & path) const
{
  const auto it = m_assetsByPath.find(path);
  if (it == m_assetsByPath.end() || it->second.empty())
  {
    return {};
  }
  return *it->second.back();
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
