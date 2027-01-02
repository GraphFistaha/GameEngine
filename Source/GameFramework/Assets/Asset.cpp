//=========================================
/// \file    Asset.cpp
/// \brief   Implements inline storage for asset metadata.
//=========================================
#include "Asset.hpp"

#include <new>
#include <utility>

#include <Assets/AssetsRegistry.hpp>

namespace GameFramework
{

/// Stores the category, identifier and virtual path of a catalog entry.
struct Asset::Impl final
{
  AssetType m_type;
  Uuid m_uuid;
  std::filesystem::path m_path;
};

#define TO_IMPL(member)       reinterpret_cast<Impl *>(member)
#define TO_CONST_IMPL(member) reinterpret_cast<const Impl *>(member)

//--------------------------------------------
//
// Constructs the empty value used for failed lookups.
//
//--------------------------------------------
Asset::Asset()
  : Asset(AssetTypes::Unknown, Uuid{}, {})
{
}

//--------------------------------------------
//
// Creates metadata for a catalog entry.
//
//--------------------------------------------
Asset::Asset(AssetType type, const Uuid & uuid, const std::filesystem::path & path)
{
  static_assert(alignof(Impl) <= alignof(Asset));
  static_assert(sizeof(Impl) <= sizeof(Asset::m_impl));
  if (type && GetAssetsRegistry().IsAssetTypeRegistered(type))
  {
    new (m_impl) Impl{type, uuid, path};
  }
  else
  {
    new (m_impl) Impl{};
  }
}

//--------------------------------------------
//
// Releases the stored path.
//
//--------------------------------------------
Asset::~Asset() noexcept
{
  TO_IMPL(m_impl)->~Impl();
}

//--------------------------------------------
//
// Transfers metadata from another asset.
//
//--------------------------------------------
Asset::Asset(Asset && rhs) noexcept
{
  new (m_impl) Impl(std::move(*TO_IMPL(rhs.m_impl)));
}

//--------------------------------------------
//
// Replaces metadata by moving from another asset.
//
//--------------------------------------------
Asset & Asset::operator=(Asset && rhs) noexcept
{
  if (this != &rhs)
  {
    *TO_IMPL(m_impl) = std::move(*TO_IMPL(rhs.m_impl));
  }
  return *this;
}

//--------------------------------------------
//
// Copies the metadata and its path.
//
//--------------------------------------------
Asset::Asset(const Asset & rhs)
{
  new (m_impl) Impl(*TO_CONST_IMPL(rhs.m_impl));
}

//--------------------------------------------
//
// Replaces metadata with an independent copy.
//
//--------------------------------------------
Asset & Asset::operator=(const Asset & rhs)
{
  if (this != &rhs)
  {
    *TO_IMPL(m_impl) = *TO_CONST_IMPL(rhs.m_impl);
  }
  return *this;
}

//--------------------------------------------
//
// Recognizes metadata with a registered asset type.
//
//--------------------------------------------
Asset::operator bool() const noexcept
{
  return GetType() != AssetTypes::Unknown;
}

//--------------------------------------------
//
// Returns the catalog identifier.
//
//--------------------------------------------
Uuid Asset::GetUUID() const noexcept
{
  return TO_CONST_IMPL(m_impl)->m_uuid;
}

//--------------------------------------------
//
// Returns the virtual path.
//
//--------------------------------------------
std::filesystem::path Asset::GetPath() const noexcept
{
  return TO_CONST_IMPL(m_impl)->m_path;
}

//--------------------------------------------
//
// Returns the asset category.
//
//--------------------------------------------
AssetType Asset::GetType() const noexcept
{
  return TO_CONST_IMPL(m_impl)->m_type;
}

//--------------------------------------------
//
// Supports the legacy readiness query.
//
//--------------------------------------------
bool IAssetData::IsReadyToUse() const noexcept
{
  return true;
}

} // namespace GameFramework
