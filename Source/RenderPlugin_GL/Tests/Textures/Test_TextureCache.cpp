//=========================================
/// \file Test_TextureCache.cpp
/// \brief Verifies texture reuse and cache failure lifetime.
//=========================================
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <tuple>
#include <utility>

#include <Assets/AssetsRegistry.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Files/FileManager.hpp>
#include <Tests/TestWindow.hpp>
#include <Tests/Textures/ContextTrace.hpp>
#include <Textures/BindlessTexturePalette.hpp>
#include <Textures/TextureCache.hpp>

namespace
{
using namespace GameFramework;
using namespace RenderPluginGL;

//--------------------------------------------
//
// Resolve one mounted image with multiple sampler configurations.
//
// 1. Mount a one-pixel image and install test bindless functions counting residency changes.
// 2. Resolve diffuse then normal slots with the same asset and sampler. Expect one allocation.
// 3. Change the sampler and verify that the resolved handle and allocation are distinct.
// 4. Simulate an upload error for a third sampler. Verify rollback and cached failure.
// 5. Destroy the cache and verify every allocation has been retired.
//
//--------------------------------------------
TEST_CASE("Texture cache shares pictures across semantics and rolls back failed uploads",
          "[OpenGL][Textures]")
{
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "CacheTextures";
  std::filesystem::create_directories(root);
  std::ofstream(root / "Sample.ppm", std::ios::binary) << "P6\n1 1\n255\nRGB";
  GetFileManager().Mount("CacheTextures", CreateDirectoryMountPoint(root));
  GetAssetsRegistry();
  TextureSlot slot{TextureSemantic::Diffuse,
                   Asset(AssetTypes::Picture, Uuid::MakeRandomUuid(), "CacheTextures/Sample.ppm"),
                   {}};
  REQUIRE(slot.picture);
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  using Counters = std::tuple<unsigned, unsigned, GLenum>;
  Counters counters{};
  const auto trace = Tests::AttachTrace(counters);
  const auto & [created, retired, error] = counters;
  glGetTextureSamplerHandleARB = [](GLuint texture, GLuint) -> GLuint64
  {
    return texture;
  };
  glMakeTextureHandleResidentARB = [](GLuint64)
  {
    ++std::get<0>(Tests::ActiveTrace<Counters>());
  };
  glIsTextureHandleResidentARB = [](GLuint64) -> GLboolean
  {
    return GL_TRUE;
  };
  glMakeTextureHandleNonResidentARB = [](GLuint64)
  {
    ++std::get<1>(Tests::ActiveTrace<Counters>());
  };
  {
    TextureCache cache(std::make_unique<BindlessTexturePalette>());
    const std::optional<TextureHandle> first = cache.Resolve(slot);
    REQUIRE(first);
    slot.semantic = TextureSemantic::Normal;
    CHECK(cache.Resolve(slot) == first);
    CHECK(created == 1);

    slot.sampler.wrapU = TextureWrap::ClampToEdge;
    const std::optional<TextureHandle> second = cache.Resolve(slot);
    REQUIRE(second);
    CHECK(second != first);
    CHECK(created == 2);
    CHECK(cache.Bind());

    glTexSubImage2D =
      [](GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)
    {
      std::get<2>(Tests::ActiveTrace<Counters>()) = GL_OUT_OF_MEMORY;
    };
    glGetError = []() -> GLenum
    {
      return std::exchange(std::get<2>(Tests::ActiveTrace<Counters>()), GL_NO_ERROR);
    };
    slot.sampler.wrapV = TextureWrap::MirroredRepeat;
    CHECK_FALSE(cache.Resolve(slot));
    CHECK_FALSE(cache.Resolve(slot));
    CHECK(created == 3);
    CHECK(retired == 1);
  }
  CHECK(retired == created);
}
} // namespace
