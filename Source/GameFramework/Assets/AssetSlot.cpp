//=========================================
/// \file    AssetSlot.cpp
/// \brief   Resolves and serializes typed asset selections.
//=========================================
#include "AssetSlot.hpp"

#include <Assets/AssetsRegistry.hpp>

namespace GameFramework
{
//--------------------------------------------
//
// Creates an empty slot restricted to the supplied type.
//
//--------------------------------------------
AssetSlot::AssetSlot(AssetType type)
  : m_assetType(type)
{
}

//--------------------------------------------
//
// Releases the slot selection.
//
//--------------------------------------------
AssetSlot::~AssetSlot()
{
  ClearAsset();
}

//--------------------------------------------
//
// Selects a matching UUID and preserves the selection on failure.
//
//--------------------------------------------
void AssetSlot::SetAsset(const Uuid & uuid)
{
  const Asset * foundAsset = GetAssetsRegistry().GetAsset(uuid);
  if (foundAsset && foundAsset->GetType() == m_assetType)
  {
    m_asset = const_cast<Asset *>(foundAsset);
  }
}

//--------------------------------------------
//
// Selects a matching path and preserves the selection on failure.
//
//--------------------------------------------
void AssetSlot::SetAsset(const std::filesystem::path & path)
{
  const Asset * foundAsset = GetAssetsRegistry().GetAsset(path);
  if (foundAsset && foundAsset->GetType() == m_assetType)
  {
    m_asset = const_cast<Asset *>(foundAsset);
  }
}

//--------------------------------------------
//
// Clears the selection.
//
//--------------------------------------------
void AssetSlot::ClearAsset()
{
  m_asset = nullptr;
}

//--------------------------------------------
//
// Borrows the selected entry or returns null.
//
//--------------------------------------------
const Asset * AssetSlot::GetAsset() const noexcept
{
  return m_asset;
}

//--------------------------------------------
//
// Resolves the serialized UUID.
//
//--------------------------------------------
size_t AssetSlot::ReadBinary(IBinaryFileReader & stream, AssetSlot & slot)
{
  Uuid assetUuid;
  size_t result = stream.ReadValue(assetUuid);
  slot.SetAsset(assetUuid);
  return result;
}

//--------------------------------------------
//
// Writes the selected UUID.
//
//--------------------------------------------
void AssetSlot::WriteBinary(IBinaryFileWriter & stream, const AssetSlot & slot)
{
  stream.WriteValue(slot.m_asset->GetUUID());
}

} // namespace GameFramework
