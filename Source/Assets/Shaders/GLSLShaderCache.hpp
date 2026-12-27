#pragma once

#include <Assets_def.h>

#include <memory>
#include <unordered_map>

#include <Assets/AssetCache.hpp>
#include <Shaders/GLSLShader.hpp>

namespace Assets
{
/// Shares successfully loaded shader sources by UUID on the launcher thread.
class ASSETS_API GLSLShaderCache final : public GameFramework::IAssetCache
{
public:
  using CachedAsset = GLSLShader;

private:
  /// Loads synchronously regardless of the async hint. Failures are retryable.
  virtual std::shared_ptr<GameFramework::IAssetData> LoadBase(const GameFramework::Asset * asset,
                                                              bool async) override;
  /// Returns a cached source without reading or inserting.
  virtual std::shared_ptr<GameFramework::IAssetData> GetBase(
    const GameFramework::Asset * asset) const noexcept override;

  std::unordered_map<GameFramework::Uuid, std::shared_ptr<GLSLShader>> m_shaders;
};
} // namespace Assets
