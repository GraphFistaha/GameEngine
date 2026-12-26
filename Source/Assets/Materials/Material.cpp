//=========================================
/// \file    Material.cpp
/// \brief   Stores and serializes validated surface configurations.
//=========================================
#include "Material.hpp"

#include <string>
#include <utility>

#include <Files/FileStream.hpp>
#include <nlohmann/json.hpp>

namespace Assets
{
//--------------------------------------------
//
// Take ownership of the validated logical shader path.
//
//--------------------------------------------
Material::Material(std::filesystem::path fragmentShader)
  : m_fragmentShader(std::move(fragmentShader))
{
}

//--------------------------------------------
//
// Return the path used by the asset registry.
//
//--------------------------------------------
const std::filesystem::path & Material::GetFragmentShader() const & noexcept
{
  return m_fragmentShader;
}

//--------------------------------------------
//
// Escape non-ASCII characters so the text stream's locale cannot change the path.
//
//--------------------------------------------
void Material::WriteText(GameFramework::ITextFileWriter & stream, const Material & material)
{
  const std::u8string shader = material.GetFragmentShader().generic_u8string();
  const nlohmann::json document = {{"fragmentShader", std::string(shader.begin(), shader.end())}};
  const std::string text = document.dump(-1, ' ', true /*ensure_ascii*/);
  stream.WriteLine(std::wstring(text.begin(), text.end()));
}
} // namespace Assets
