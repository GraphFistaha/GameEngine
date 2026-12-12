//=========================================
/// \file MaterialAsset.cpp
/// \brief Loads material settings from the virtual file system.
/// \author GraphFistaha
//=========================================
#include "MaterialAsset.hpp"

#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include <Assets/AssetCache.hpp>
#include <Files/FileManager.hpp>
#include <GameFramework.hpp>
#include <nlohmann/json.hpp>

namespace Assets
{
static_assert(GameFramework::ReadableAsset<MaterialAsset>);

namespace
{
using Json = nlohmann::json;

/// @brief Reads a required, nonempty virtual path encoded as UTF-8.
std::filesystem::path ReadPath(const Json & object, const char * field)
{
  const auto & value = object.at(field).get_ref<const std::string &>();
  if (value.empty() || value.find(char{}) != value.npos)
    throw std::runtime_error(std::string(field) + " must be a nonempty virtual path");
  return std::filesystem::path(std::u8string(value.begin(), value.end()));
}

/// @brief Reads one optional wrapping mode.
TextureWrap ReadWrap(const Json & object, const char * field)
{
  const auto value = object.value(field, std::string("clampToEdge"));
  if (value == "clampToEdge")
    return TextureWrap::ClampToEdge;
  if (value == "repeat")
    return TextureWrap::Repeat;
  if (value == "mirroredRepeat")
    return TextureWrap::MirroredRepeat;
  throw std::runtime_error(std::string("Invalid wrap mode in ") + field);
}

/// @brief Reads one optional single-level filter.
TextureFilter ReadFilter(const Json & object, const char * field)
{
  const auto value = object.value(field, std::string("linear"));
  if (value == "linear")
    return TextureFilter::Linear;
  if (value == "nearest")
    return TextureFilter::Nearest;
  throw std::runtime_error(std::string("Invalid filter in ") + field);
}
} // namespace

MaterialAsset::MaterialAsset(std::filesystem::path shader, std::optional<MaterialTexture> texture)
  : m_shader(std::move(shader))
  , m_texture(std::move(texture))
{
}

std::shared_ptr<MaterialAsset> MaterialAsset::Read(const std::filesystem::path & path)
{
  try
  {
    const auto file = GameFramework::GetFileManager().OpenReadBinary(path);
    if (!file)
      throw std::runtime_error("Cannot open file");

    std::string source(file->Size(), char{});
    const auto bytes = std::as_writable_bytes(std::span(source));
    for (size_t offset = 0; offset < bytes.size();)
    {
      const auto count = file->Read(bytes.subspan(offset));
      if (!count)
        throw std::runtime_error("Incomplete file");
      offset += count;
    }

    if (source.find(char{}) != source.npos)
      throw std::runtime_error("Unexpected NUL byte");

    const auto document = Json::parse(source);
    auto shader = ReadPath(document, "fragmentShader");
    std::optional<MaterialTexture> texture;
    if (const auto entry = document.find("texture"); entry != document.end())
    {
      texture = MaterialTexture{ReadPath(*entry, "path"),
                                {ReadWrap(*entry, "wrapS"), ReadWrap(*entry, "wrapT"),
                                 ReadFilter(*entry, "minFilter"), ReadFilter(*entry, "magFilter")}};
    }
    return std::shared_ptr<MaterialAsset>(new MaterialAsset(std::move(shader), std::move(texture)));
  }
  catch (const std::exception & error)
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Cannot load material ", path, ". ",
                       error.what());
    return {};
  }
}

bool MaterialAsset::IsReadyToUse() const noexcept
{
  return !m_shader.empty();
}

std::filesystem::path MaterialAsset::GetFragmentShader() const
{
  return m_shader;
}

std::optional<MaterialTexture> MaterialAsset::GetTexture() const
{
  return m_texture;
}
} // namespace Assets
