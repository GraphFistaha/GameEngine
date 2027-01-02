//=========================================
/// \file    AssetSlot.cpp
/// \brief   Resolves and serializes typed asset selections.
//=========================================
#include "AssetSlot.hpp"

#include <utility>

#include <Assets/AssetsRegistry.hpp>

namespace GameFramework
{
//--------------------------------------------
//
// Creates an empty slot restricted to the supplied type.
//
//--------------------------------------------
AssetSlot::AssetSlot(AssetType type)
  : m_assetType(GetAssetsRegistry().IsAssetTypeRegistered(type) ? type : AssetTypes::Unknown)
{
}

//--------------------------------------------
//
// Releases the slot selection.
//
//--------------------------------------------
AssetSlot::~AssetSlot() noexcept = default;

//--------------------------------------------
//
// Selects a matching UUID and preserves the selection on failure.
//
//--------------------------------------------
void AssetSlot::SetAsset(const Uuid & uuid)
{
  Asset foundAsset = GetAssetsRegistry().GetAsset(uuid);
  if (foundAsset && foundAsset.GetType() == m_assetType)
  {
    m_asset = std::move(foundAsset);
  }
}

//--------------------------------------------
//
// Selects a matching path and preserves the selection on failure.
//
//--------------------------------------------
void AssetSlot::SetAsset(const std::filesystem::path & path)
{
  Asset foundAsset = GetAssetsRegistry().GetAsset(path);
  if (foundAsset && foundAsset.GetType() == m_assetType)
  {
    m_asset = std::move(foundAsset);
  }
}

//--------------------------------------------
//
// Clears the selection.
//
//--------------------------------------------
void AssetSlot::ClearAsset()
{
  m_asset = {};
}

//--------------------------------------------
//
// Returns an independent copy or an empty asset when cleared.
//
//--------------------------------------------
Asset AssetSlot::GetAsset() const
{
  return m_asset;
}

//--------------------------------------------
//
// Resolves a complete UUID and clears the slot for a null UUID.
//
//--------------------------------------------
size_t AssetSlot::ReadBinary(IBinaryFileReader & stream, AssetSlot & slot)
{
  Uuid assetUuid;
  const size_t result = stream.ReadValue(assetUuid);
  if (result == 16)
  {
    if (assetUuid.IsNull())
    {
      slot.ClearAsset();
    }
    else
    {
      slot.SetAsset(assetUuid);
    }
  }
  return result;
}

//--------------------------------------------
//
// Writes the selected UUID or a null UUID for an empty slot.
//
//--------------------------------------------
void AssetSlot::WriteBinary(IBinaryFileWriter & stream, const AssetSlot & slot)
{
  stream.WriteValue(slot.m_asset.GetUUID());
}

} // namespace GameFramework
