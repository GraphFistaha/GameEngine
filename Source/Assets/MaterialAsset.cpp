#include "MaterialAsset.hpp"

#include <span>
#include <stdexcept>
#include <string>
#include <utility>

#include <Files/FileManager.hpp>
#include <GameFramework.hpp>
#include <nlohmann/json.hpp>

namespace Assets
{
namespace
{
using Json = nlohmann::json;
using Wrap = MaterialAsset::Wrap;
using Filter = MaterialAsset::Filter;

/// @brief Reads a required, nonempty virtual path encoded as UTF-8.
std::filesystem::path ReadPath(const Json & object, const char * field)
{
  const auto & value = object.at(field).get_ref<const std::string &>();
  if (value.empty() || value.find(char{}) != value.npos)
    throw std::runtime_error(std::string(field) + " must be a nonempty virtual path");
  return std::filesystem::path(std::u8string(value.begin(), value.end()));
}

/// @brief Reads one optional wrapping mode.
Wrap ReadWrap(const Json & object, const char * field)
{
  const auto value = object.value(field, std::string("clampToEdge"));
  if (value == "clampToEdge")
    return Wrap::ClampToEdge;
  if (value == "repeat")
    return Wrap::Repeat;
  if (value == "mirroredRepeat")
    return Wrap::MirroredRepeat;
  throw std::runtime_error(std::string("Invalid wrap mode in ") + field);
}

/// @brief Reads one optional single-level filter.
Filter ReadFilter(const Json & object, const char * field)
{
  const auto value = object.value(field, std::string("linear"));
  if (value == "linear")
    return Filter::Linear;
  if (value == "nearest")
    return Filter::Nearest;
  throw std::runtime_error(std::string("Invalid filter in ") + field);
}
} // namespace

MaterialAsset::MaterialAsset(std::filesystem::path shader, std::optional<Texture> texture)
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
    std::optional<Texture> texture;
    if (const auto entry = document.find("texture"); entry != document.end())
    {
      texture = Texture{ReadPath(*entry, "path"),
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

const std::filesystem::path & MaterialAsset::GetFragmentShader() const noexcept
{
  return m_shader;
}

const std::optional<MaterialAsset::Texture> & MaterialAsset::GetTexture() const noexcept
{
  return m_texture;
}
} // namespace Assets
