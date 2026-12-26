//=========================================
/// \file    MaterialCache.cpp
/// \brief   Resolves material JSON into shared, validated material data.
//=========================================
#include "MaterialCache.hpp"

#include <span>
#include <string>
#include <utility>

#include <GameFramework.hpp>
#include <nlohmann/json.hpp>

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
// Read the complete UTF-8 document and validate the logical shader reference.
//
//--------------------------------------------
std::filesystem::path MaterialCache::ReadFragmentShader(const std::filesystem::path & materialPath)
{
  const GameFramework::BinaryFileReaderUPtr file =
    GameFramework::GetFileManager().OpenReadBinary(materialPath);
  if (!file)
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Missing material ", materialPath);
    return {};
  }

  std::string text(file->Size(), '\0');
  if (file->Read(std::as_writable_bytes(std::span(text))) != text.size() ||
      text.find('\0') != std::string::npos)
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Invalid material data ",
                       materialPath);
    return {};
  }

  const nlohmann::json document = nlohmann::json::parse(text, nullptr, false /*allow_exceptions*/);
  const auto field = document.find("fragmentShader");
  if (field == document.end() || !field->is_string() ||
      field->get_ref<const std::string &>().empty())
  {
    GameFramework::Log(GameFramework::LogMessageType::Error,
                       "Expected JSON with a nonempty fragmentShader string in ", materialPath);
    return {};
  }

  const std::string & name = field->get_ref<const std::string &>();
  const std::filesystem::path path(std::u8string(name.begin(), name.end()));
  const GameFramework::Asset * shader = GameFramework::GetAssetsRegistry().GetAsset(path);
  if (!shader || shader->GetType() != GameFramework::AssetType::ShaderSource)
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Unknown shader source ", path,
                       " in material ", materialPath);
    return {};
  }
  return shader->GetPath();
}

//--------------------------------------------
//
// Cache a validated material or remember one failed load per UUID.
//
//--------------------------------------------
std::shared_ptr<GameFramework::IAssetData> MaterialCache::LoadBase(
  const GameFramework::Asset * asset, bool /*async*/)
{
  if (!asset || asset->GetType() != GameFramework::AssetType::Material)
  {
    return {};
  }

  const GameFramework::Uuid id = asset->GetUUID();
  const auto existing = m_materials.find(id);
  if (existing != m_materials.end())
  {
    return existing->second;
  }

  std::filesystem::path shader = ReadFragmentShader(asset->GetPath());
  std::shared_ptr<Material> material;
  if (!shader.empty())
  {
    material.reset(new Material(std::move(shader)));
  }
  m_materials.emplace(id, material);
  return material;
}

//--------------------------------------------
//
// Look up a material without reading files or changing the cache.
//
//--------------------------------------------
std::shared_ptr<GameFramework::IAssetData> MaterialCache::GetBase(
  const GameFramework::Asset * asset) const noexcept
{
  if (!asset || asset->GetType() != GameFramework::AssetType::Material)
  {
    return {};
  }
  const auto existing = m_materials.find(asset->GetUUID());
  return existing == m_materials.end() ? nullptr : existing->second;
}
} // namespace Assets
