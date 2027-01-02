//=========================================
/// \file Test_TextureSlot.cpp
/// \brief Verifies fixed material texture semantics and sampler serialization.
//=========================================
#include <filesystem>
#include <fstream>
#include <memory>

#include <Assets/AssetsRegistry.hpp>
#include <catch2/catch_test_macros.hpp>
#include <Render/Materials/Material.hpp>

namespace
{
using namespace GameFramework;

//--------------------------------------------
//
// Resolve named slots independently of declaration order.
//
// 1. Register a fragment shader and two pictures, then load a normal-first material.
// 2. Check its slot names, references and default and explicit sampler settings.
// 3. Round-trip through WriteText and check every field.
// 4. Reject unknown or duplicate semantics, bad paths, wrong asset types and invalid samplers.
//
//--------------------------------------------
TEST_CASE("Material texture slots retain their semantics and sampling options",
          "[Material][Textures]")
{
  const std::filesystem::path root = std::filesystem::path(ASSETS_TEST_DIRECTORY) / "SurfaceSlots";
  std::filesystem::create_directories(root);
  std::ofstream(root / ".assetList")
    << "uuid;type;path\n"
    << Uuid::MakeRandomUuid().ToString() << ";ShaderSource;Surface.frag\n"
    << Uuid::MakeRandomUuid().ToString() << ";Picture;Albedo.png\n"
    << Uuid::MakeRandomUuid().ToString() << ";Picture;Normals.png\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Surface.mat\n"
    << Uuid::MakeRandomUuid().ToString() << ";Material;Saved.mat\n";
  const std::filesystem::path source = root / "Surface.mat";
  std::ofstream(source) << R"({
    "fragmentShader": "Surface.frag",
    "textures": [
      {"slot": "normal", "path": "Normals.png"},
      {"slot": "diffuse", "path": "Albedo.png", "sampler": {
        "minFilter": "nearest", "magFilter": "linear", "wrapU": "mirroredRepeat", "wrapV": "clampToEdge"
      }}
    ]
  })";
  std::ofstream(root / "Saved.mat").close();
  GetAssetsRegistry().LoadDatabase(root);

  const std::shared_ptr<Material> material = Material::ReadText("Surface.mat");
  REQUIRE(material);
  {
    const TextFileWriterUPtr file = OpenTextFileWrite(root / "Saved.mat");
    REQUIRE(file);
    Material::WriteText(*file, *material);
  }
  const std::shared_ptr<Material> saved = Material::ReadText("Saved.mat");
  REQUIRE(saved);
  const SamplerDesc expected{TextureFilter::Nearest, TextureFilter::Linear,
                             TextureWrap::MirroredRepeat, TextureWrap::ClampToEdge};
  for (const Material * current : {material.get(), saved.get()})
  {
    const std::span<const TextureSlot> slots = current->GetTextures();
    REQUIRE(slots.size() == 2);
    CHECK(slots[0].semantic == TextureSemantic::Normal);
    CHECK(slots[0].picture.GetPath() == "Normals.png");
    CHECK(slots[0].sampler == SamplerDesc{});
    CHECK(slots[1].semantic == TextureSemantic::Diffuse);
    CHECK(slots[1].picture.GetPath() == "Albedo.png");
    CHECK(slots[1].sampler == expected);
  }

  for (const char * slots :
       {R"({})", R"([{"slot":"height","path":"Albedo.png"}])",
        R"([{"slot":"normal","path":"Normals.png"},{"slot":"normal","path":"Albedo.png"}])",
        R"([{"slot":"normal","path":"Missing.png"}])",
        R"([{"slot":"diffuse","path":"Surface.frag"}])",
        R"([{"slot":"diffuse","path":"Albedo.png","sampler":{"minFilter":"unknown"}}])",
        R"([{"slot":"normal","path":"Normals.png","sampler":{"wrapV":1}}])"})
  {
    CAPTURE(slots);
    std::ofstream(source) << R"({"fragmentShader":"Surface.frag","textures":)" << slots << "}";
    CHECK_FALSE(Material::ReadText("Surface.mat"));
  }
  GetAssetsRegistry().DeleteDatabase(root);
}
} // namespace
