//=========================================
/// \file    Material.cpp
/// \brief   Stores and serializes validated surface configurations.
//=========================================
#include "Material.hpp"

#include <span>
#include <string>
#include <utility>

#include <Assets/AssetsRegistry.hpp>
#include <Files/FileManager.hpp>
#include <GameFramework.hpp>
#include <nlohmann/json.hpp>

namespace GameFramework
{
//--------------------------------------------
//
// Take ownership of the validated logical shader asset.
//
//--------------------------------------------
Material::Material(Asset fragmentShader)
  : m_fragmentShader(std::move(fragmentShader))
{
}

//--------------------------------------------
//
// Return independent shader metadata.
//
//--------------------------------------------
Asset Material::GetFragmentShader() const
{
  return m_fragmentShader;
}

//--------------------------------------------
//
// Read the complete UTF-8 document and validate the logical shader reference.
//
//--------------------------------------------
std::shared_ptr<Material> Material::ReadText(const std::filesystem::path & materialPath)
{
  if (materialPath.empty())
  {
    Log(LogMessageType::Error, "Empty material path");
    return {};
  }

  const BinaryFileReaderUPtr file = GetFileManager().OpenReadBinary(materialPath);
  if (!file)
  {
    Log(LogMessageType::Error, "Missing material ", materialPath);
    return {};
  }

  std::string text(file->Size(), '\0');
  if (file->Read(std::as_writable_bytes(std::span(text))) != text.size() ||
      text.find('\0') != std::string::npos)
  {
    Log(LogMessageType::Error, "Invalid material data ", materialPath);
    return {};
  }

  const nlohmann::json document = nlohmann::json::parse(text, nullptr, false /*allow_exceptions*/);
  const auto field = document.find("fragmentShader");
  if (field == document.end() || !field->is_string() ||
      field->get_ref<const std::string &>().empty())
  {
    Log(LogMessageType::Error, "Expected JSON with a nonempty fragmentShader string in ",
        materialPath);
    return {};
  }

  const std::string & name = field->get_ref<const std::string &>();
  const std::filesystem::path path(std::u8string(name.begin(), name.end()));
  const Asset shader = GetAssetsRegistry().GetAsset(path);
  if (!shader || shader.GetType() != AssetTypes::ShaderSource)
  {
    Log(LogMessageType::Error, "Unknown shader source ", path, " in material ", materialPath);
    return {};
  }
  return std::shared_ptr<Material>(new Material(shader));
}

//--------------------------------------------
//
// Escape non-ASCII characters so the text stream's locale cannot change the path.
//
//--------------------------------------------
void Material::WriteText(ITextFileWriter & stream, const Material & material)
{
  const std::u8string shader = material.m_fragmentShader.GetPath().generic_u8string();
  const nlohmann::json document = {{"fragmentShader", std::string(shader.begin(), shader.end())}};
  const std::string text = document.dump(-1, ' ', true /*ensure_ascii*/);
  stream.WriteLine(std::wstring(text.begin(), text.end()));
}
} // namespace GameFramework
