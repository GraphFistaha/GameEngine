#include "MaterialAssetCache.hpp"

namespace Assets
{
MaterialAssetCache::MaterialAssetCache() = default;

std::shared_ptr<MaterialAsset> MaterialAssetCache::Reload(const GameFramework::Asset * asset)
{
  if (!asset)
    return {};

  return m_materials.insert_or_assign(asset->GetUUID(), MaterialAsset::Read(asset->GetPath()))
    .first->second;
}

std::shared_ptr<GameFramework::IAssetData> MaterialAssetCache::LoadBase(
  const GameFramework::Asset * asset, bool)
{
  if (!asset)
    return {};
  const auto entry = m_materials.find(asset->GetUUID());
  return entry == m_materials.end() ? Reload(asset) : entry->second;
}

std::shared_ptr<GameFramework::IAssetData> MaterialAssetCache::GetBase(
  const GameFramework::Asset * asset) const noexcept
{
  if (!asset)
    return {};
  const auto entry = m_materials.find(asset->GetUUID());
  return entry == m_materials.end() ? nullptr : entry->second;
}
} // namespace Assets
