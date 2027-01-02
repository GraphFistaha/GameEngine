#include <filesystem>
#include <fstream>
#include <memory>

#include <Assets.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Files/FileManager.hpp>
#include <Files/MountPoint.hpp>

namespace
{
using namespace Assets;
using namespace GameFramework;

//--------------------------------------------
//
// Verify synchronous reads and shared shader ownership.
//
// 1. Register the cache and retry an initially empty file after writing it.
// 2. Check identity by UUID and reject invalid metadata even on hits.
// 3. Keep the shader alive after cache teardown.
//
//--------------------------------------------
TEST_CASE("GLSL cache shares successful reads and retries failures", "[GLSLShaderCache]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "Cache";
  std::filesystem::create_directories(root);
  std::ofstream(root / "retry.vert").close();
  GetFileManager().Mount("Cache", CreateDirectoryMountPoint(root));
  const Asset source(AssetTypes::ShaderSource, Uuid::MakeRandomUuid(), "Cache/retry.vert");
  const Asset other(AssetTypes::ShaderSource, Uuid::MakeRandomUuid(), source.GetPath());
  const Asset wrong(AssetTypes::Material, source.GetUUID(), source.GetPath());
  const Asset empty(AssetTypes::ShaderSource, source.GetUUID(), {});
  const Asset invalid(AssetTypes::ShaderSource, {}, source.GetPath());
  std::shared_ptr<GLSLShader> held;
  {
    CacheRegistration registration;
    GLSLShaderCache * cache = GetAssetCacheRegistry().Get<GLSLShaderCache>();
    REQUIRE(cache);
    CHECK_FALSE(cache->Get<GLSLShader>(&source));
    CHECK_FALSE(cache->Load<GLSLShader>(&source));
    std::ofstream(root / "retry.vert") << "void main() {}";
    held = cache->Load<GLSLShader>(&source);
    REQUIRE(held);
    CHECK(cache->Get<GLSLShader>(&source) == held);
    CHECK(cache->Load<GLSLShader>(&source, false) == held);
    const std::shared_ptr<GLSLShader> second = cache->Load<GLSLShader>(&other);
    REQUIRE(second);
    CHECK(second != held);
    CHECK_FALSE(cache->Load<GLSLShader>(nullptr));
    for (const Asset * asset : {&wrong, &empty, &invalid})
    {
      CHECK_FALSE(cache->Load<GLSLShader>(asset));
      CHECK_FALSE(cache->Get<GLSLShader>(asset));
    }
  }
  CHECK_FALSE(GetAssetCacheRegistry().Get<GLSLShaderCache>());
  CHECK(held->GetSource() == "void main() {}");
}
} // namespace
