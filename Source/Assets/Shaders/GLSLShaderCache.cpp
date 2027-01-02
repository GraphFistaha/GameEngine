#include "GLSLShaderCache.hpp"

namespace Assets
{
namespace
{
/// Reject invalid metadata before looking up a potentially matching UUID.
bool IsShader(const GameFramework::Asset * asset) noexcept
{
  return asset && asset->GetType() == GameFramework::AssetTypes::ShaderSource && asset->GetUUID() &&
         !asset->GetPath().empty();
}
} // namespace

//--------------------------------------------
//
// Reuse loaded sources and publish only successful reads.
//
//--------------------------------------------
std::shared_ptr<GameFramework::IAssetData> GLSLShaderCache::LoadBase(
  const GameFramework::Asset * asset, bool /*async*/)
{
  if (!IsShader(asset))
  {
    return {};
  }
  const GameFramework::Uuid uuid = asset->GetUUID();
  const auto found = m_shaders.find(uuid);
  if (found != m_shaders.end())
  {
    return found->second;
  }

  const std::shared_ptr<GLSLShader> shader = GLSLShader::ReadText(asset->GetPath());
  if (shader)
  {
    m_shaders.emplace(uuid, shader);
  }
  return shader;
}

//--------------------------------------------
//
// Look up a source without initiating a read.
//
//--------------------------------------------
std::shared_ptr<GameFramework::IAssetData> GLSLShaderCache::GetBase(
  const GameFramework::Asset * asset) const noexcept
{
  if (!IsShader(asset))
  {
    return {};
  }
  const auto found = m_shaders.find(asset->GetUUID());
  return found == m_shaders.end() ? nullptr : found->second;
}
} // namespace Assets
