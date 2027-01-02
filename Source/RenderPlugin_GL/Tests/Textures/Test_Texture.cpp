//=========================================
/// \file Test_Texture.cpp
/// \brief Exercises real texture storage with context-local bindless stubs.
//=========================================
#include <array>
#include <memory>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <Tests/TestWindow.hpp>
#include <Tests/Textures/ContextTrace.hpp>
#include <Textures/BindlessTexturePalette.hpp>

namespace
{
using namespace GameFramework;
using namespace RenderPluginGL;

static_assert(!std::is_copy_constructible_v<Texture>);
static_assert(std::is_nothrow_move_constructible_v<Texture>);
static_assert(std::is_nothrow_move_assignable_v<Texture>);

using Handles = std::tuple<GLuint, GLuint, std::vector<GLuint64>, std::vector<GLuint64>>;

//--------------------------------------------
//
// Simulate resident handles on drivers without the optional extension.
//
//--------------------------------------------
void InstallHandleStubs()
{
  glGetTextureSamplerHandleARB = [](GLuint texture, GLuint sampler) -> GLuint64
  {
    std::get<0>(Tests::ActiveTrace<Handles>()) = texture;
    std::get<1>(Tests::ActiveTrace<Handles>()) = sampler;
    return (GLuint64{0xffc01234} << 32) | texture;
  };
  glMakeTextureHandleResidentARB = [](GLuint64 handle)
  {
    std::get<2>(Tests::ActiveTrace<Handles>()).push_back(handle);
  };
  glIsTextureHandleResidentARB = [](GLuint64 handle) -> GLboolean
  {
    const std::vector<GLuint64> & acquired = std::get<2>(Tests::ActiveTrace<Handles>());
    return !acquired.empty() && acquired.back() == handle ? GL_TRUE : GL_FALSE;
  };
  glMakeTextureHandleNonResidentARB = [](GLuint64 handle)
  {
    CHECK(glIsTexture(static_cast<GLuint>(handle)) == GL_TRUE);
    std::get<3>(Tests::ActiveTrace<Handles>()).push_back(handle);
  };
}

//--------------------------------------------
//
// Verify allocation, conversion and exclusive ownership on a GL context.
//
// 1. Reject zero width, then create a 1x1 nearest texture and check residency before upload.
// 2. Reject a short upload, transfer gray-alpha and RGB, then read the exact RGBA8 results.
// 3. Move the texture twice, replacing another resident texture, and check both retire once.
// 4. Simulate handle creation failure and check that both partial resources are released.
//
//--------------------------------------------
TEST_CASE("Texture owns a resident sampler pair before its first upload", "[OpenGL][Textures]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  Handles handles{};
  const auto trace = Tests::AttachTrace(handles);
  const auto & [lastTexture, lastSampler, acquired, retired] = handles;
  InstallHandleStubs();
  CHECK_FALSE(Texture::Create(0, 1, {}));
  {
    SamplerDesc sampler;
    sampler.minFilter = TextureFilter::Nearest;
    std::optional<Texture> texture = Texture::Create(1, 1, sampler);
    REQUIRE(texture);
    const GLuint64 handle = texture->GetHandle();
    REQUIRE(handle != 0);
    REQUIRE(acquired == std::vector<GLuint64>{handle});
    GLint filter = 0;
    glGetSamplerParameteriv(lastSampler, GL_TEXTURE_MIN_FILTER, &filter);
    CHECK(filter == GL_NEAREST);

    const std::array<unsigned char, 3> input{21, 64, 255};
    const std::span<const std::byte> bytes = std::as_bytes(std::span(input));
    CHECK_FALSE(texture->Upload(PixelFormat::RGBA8, bytes));
    glBindTexture(GL_TEXTURE_2D, lastTexture);
    REQUIRE(texture->Upload(PixelFormat::GrayAlpha8, bytes.first(2)));
    std::array<unsigned char, 4> actual{};
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual.data());
    CHECK(actual == std::array<unsigned char, 4>{21, 21, 21, 64});
    REQUIRE(texture->Upload(PixelFormat::RGB8, bytes));
    glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, actual.data());
    CHECK(actual == std::array<unsigned char, 4>{21, 64, 255, 255});
    CHECK(texture->GetHandle() == handle);
    CHECK(acquired.size() == 1);

    Texture moved(std::move(*texture));
    CHECK(texture->GetHandle() == 0);
    std::optional<Texture> other = Texture::Create(2, 1, {});
    REQUIRE(other);
    const GLuint64 replaced = other->GetHandle();
    *other = std::move(moved);
    CHECK(other->GetHandle() == handle);
    CHECK(moved.GetHandle() == 0);
    CHECK(retired == std::vector<GLuint64>{replaced});
    CHECK_FALSE(glIsTexture(lastTexture));
    CHECK_FALSE(glIsSampler(lastSampler));
  }
  REQUIRE(acquired.size() == 2);
  CHECK(retired == std::vector<GLuint64>{acquired[1], acquired[0]});
  glGetTextureSamplerHandleARB = [](GLuint texture, GLuint sampler) -> GLuint64
  {
    std::get<0>(Tests::ActiveTrace<Handles>()) = texture;
    std::get<1>(Tests::ActiveTrace<Handles>()) = sampler;
    return 0;
  };
  CHECK_FALSE(Texture::Create(1, 1, {}));
  CHECK_FALSE(glIsTexture(lastTexture));
  CHECK_FALSE(glIsSampler(lastSampler));
  CHECK(glGetError() == GL_NO_ERROR);
}

//--------------------------------------------
//
// Preserve resident handles while recycling palette entries.
//
// 1. Create a resident allocation and compare its low and high words with the driver handle.
// 2. Add 32 allocations, upload a pixel to the first and check that its handle remains stable.
// 3. Delete the first allocation, reject its stale ID and verify ID reuse.
// 4. Abandon the palette and check that no further residency calls occur.
//
//--------------------------------------------
TEST_CASE("Palette keeps exact handles across growth and recycles deleted IDs",
          "[OpenGL][Textures]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  Handles handles{};
  const auto trace = Tests::AttachTrace(handles);
  const auto & [lastTexture, lastSampler, acquired, retired] = handles;
  InstallHandleStubs();
  {
    BindlessTexturePalette palette;
    const std::optional<TextureId> first = palette.Create(1, 1, {});
    REQUIRE(first);
    CHECK(*first != InvalidTextureId);
    const TextureHandle expected{lastTexture, 0xffc01234u};
    CHECK(palette.GetHandle(*first) == expected);
    for (int i = 0; i < 32; ++i)
    {
      REQUIRE(palette.Create(1, 1, {}));
    }
    const std::array<std::byte, 4> pixels{};
    REQUIRE(palette.Upload(*first, PixelFormat::RGBA8, pixels));
    CHECK(palette.Bind());
    CHECK(palette.GetHandle(*first) == expected);
    CHECK(retired.empty());
    palette.Delete(*first);
    CHECK(palette.GetHandle(*first) == TextureHandle{});
    CHECK_FALSE(palette.Upload(*first, PixelFormat::RGBA8, pixels));
    CHECK(palette.Create(1, 1, {}) == first);
    palette.Abandon();
  }
  REQUIRE(acquired.size() == 34);
  CHECK(retired == std::vector<GLuint64>{acquired.front()});
  CHECK(glGetError() == GL_NO_ERROR);
}
} // namespace
