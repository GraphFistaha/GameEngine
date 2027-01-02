//=========================================
/// \file    MaterialCache.cpp
/// \brief   Schedules material loads and retains their results.
//=========================================
#include "MaterialCache.hpp"

#include <Game/Async.hpp>

namespace Assets
{
//--------------------------------------------
//
// Start with an empty set of material requests.
//
//--------------------------------------------
MaterialCache::MaterialCache() = default;

//--------------------------------------------
//
// Release the cache's references inside the owning library.
//
//--------------------------------------------
MaterialCache::~MaterialCache() = default;

//--------------------------------------------
//
// Cache a validated material or remember one failed load per UUID.
//
//--------------------------------------------
std::shared_ptr<GameFramework::IAssetData> MaterialCache::LoadBase(
  const GameFramework::Asset * asset, bool async)
{
  if (!asset || asset->GetType() != GameFramework::AssetTypes::Material)
  {
    return {};
  }

  const GameFramework::Uuid id = asset->GetUUID();
  const auto existing = m_materials.find(id);
  if (existing != m_materials.end())
  {
    LoadResult & result = *existing->second;
    if (!async && !result.has_value())
    {
      // Preload can finish a queued request before the launcher drains the queue.
      result = Material::ReadText(asset->GetPath());
    }
    return result.value_or(nullptr);
  }

  auto result = std::make_shared<LoadResult>();
  if (async)
  {
    const std::weak_ptr<LoadResult> pending = result;
    GameFramework::GetAsyncWorker().ScheduleTask(
      [pending, path = asset->GetPath()]
      {
        // Neither the cache nor the borrowed asset has to survive until the next frame.
        const std::shared_ptr<LoadResult> entry = pending.lock();
        if (entry && !entry->has_value())
        {
          *entry = Material::ReadText(path);
        }
      });
  }
  else
  {
    *result = Material::ReadText(asset->GetPath());
  }
  m_materials.emplace(id, result);
  return result->value_or(nullptr);
}

//--------------------------------------------
//
// Look up a material without reading files or changing the cache.
//
//--------------------------------------------
std::shared_ptr<GameFramework::IAssetData> MaterialCache::GetBase(
  const GameFramework::Asset * asset) const noexcept
{
  if (!asset || asset->GetType() != GameFramework::AssetTypes::Material)
  {
    return {};
  }
  const auto existing = m_materials.find(asset->GetUUID());
  return existing == m_materials.end() ? nullptr : existing->second->value_or(nullptr);
}
} // namespace Assets
