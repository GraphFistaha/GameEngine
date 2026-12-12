//=========================================
/// \file Material.cpp
/// \brief Implements virtual file loading for a renderer asset.
/// \author GraphFistaha
//=========================================
#include "Material.hpp"

#include <Constants.hpp>

namespace RenderPlugin
{
Material::Material(std::nullptr_t)
{
  m_shaderPath = g_shadersDirectory / "NullShader_frag.spv";
}

std::shared_ptr<Material> Material::Read(const std::filesystem::path & path)
{
  auto result = std::make_shared<Material>();
  ReadInto(path, *result);
  if (!result->IsReadyToUse())
  {
    return {};
  }
  return result;
}

void Material::ReadInto(const std::filesystem::path & path, Material & result)
{
  if (GameFramework::TextFileReaderUPtr stream = GameFramework::GetFileManager().OpenReadText(path))
  {
    ReadText(*stream, result);
  }
}

size_t Material::ReadText(GameFramework::ITextFileReader & stream, Material & material)
{
  material.m_path = stream.FullPath();
  std::wstring shaderPath;
  size_t result = stream.ReadLine(shaderPath);
  material.m_shaderPath = shaderPath;
  return result;
}

void Material::WriteText(GameFramework::ITextFileWriter & stream, const Material & material)
{
  stream.WriteLine(material.m_shaderPath.wstring());
}

bool Material::IsReadyToUse() const noexcept
{
  return !m_path.empty() && !m_shaderPath.empty();
}

} // namespace RenderPlugin
