//=========================================
/// \file AssetCache.hpp
/// \brief Declares typed asset cache operations and the asset loading contract.
/// \author GraphFistaha
//=========================================
#pragma once
#include <GameFramework_def.h>

#include <concepts>
#include <filesystem>
#include <memory>
#include <typeindex>
#include <type_traits>

#include <Assets/Asset.hpp>
#include <Utility/Utility.hpp>

namespace GameFramework
{

/// Requires runtime readiness and a public static read operation for a virtual path.
template<typename T>
concept ReadableAsset = std::derived_from<T, IAssetData>
  && requires(const std::filesystem::path & path)
  {
    { T::Read(path) } -> std::same_as<std::shared_ptr<T>>;
  };

struct IAssetCache
{
  virtual ~IAssetCache() = default;

  template<ReadableAsset T>
  std::shared_ptr<T> Load(const Asset * asset, bool async = true)
  {
    return Utils::FastDynamicCast<T>(LoadBase(asset, async));
  }

  template<ReadableAsset T>
  std::shared_ptr<T> Get(const Asset * asset) const noexcept
  {
    return Utils::FastDynamicCast<T>(GetBase(asset));
  }

  //void FreeMemory(); // to free memory of game

protected:
  virtual std::shared_ptr<IAssetData> LoadBase(const Asset * asset, bool async = true) = 0;
  virtual std::shared_ptr<IAssetData> GetBase(const Asset * asset) const noexcept = 0;
};
using AssetCacheUPtr = std::unique_ptr<IAssetCache>;

struct AssetCacheRegistry
{
  virtual ~AssetCacheRegistry() = default;

  template<typename CacheT>
    requires ReadableAsset<typename CacheT::CachedAsset>
  void ConstructCache()
  {
    AddCacheByTypeId(typeid(typename CacheT::CachedAsset), std::make_unique<CacheT>());
  }

  template<typename CacheT>
    requires ReadableAsset<typename CacheT::CachedAsset>
  void DestroyCache()
  {
    RemoveCacheByTypeId(typeid(typename CacheT::CachedAsset));
  }

  template<typename CacheT = IAssetCache, typename T = void>
    requires ((std::same_as<CacheT, IAssetCache> && ReadableAsset<T>)
      || (!std::same_as<CacheT, IAssetCache> && ReadableAsset<typename CacheT::CachedAsset>))
  CacheT * Get() const noexcept
  {
    if constexpr (std::is_same_v<CacheT, IAssetCache>)
    {
      return GetByTypeId(typeid(T));
    }
    else
    {
      return Utils::FastDynamicCast<CacheT>(GetByTypeId(typeid(typename CacheT::CachedAsset)));
    }
  }

protected:
  virtual void AddCacheByTypeId(std::type_index id, AssetCacheUPtr && cache) = 0;
  virtual AssetCacheUPtr RemoveCacheByTypeId(std::type_index id) = 0;
  virtual IAssetCache * GetByTypeId(std::type_index id) const noexcept = 0;
};

GAME_FRAMEWORK_API AssetCacheRegistry & GetAssetCacheRegistry();

} // namespace GameFramework
