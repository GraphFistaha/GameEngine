//=========================================
/// \file    Material.cpp
/// \brief   Stores and serializes validated surface configurations.
//=========================================
#include "Material.hpp"

#include <algorithm>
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
// Take ownership of the validated shader and picture metadata.
//
//--------------------------------------------
Material::Material(Asset fragmentShader, std::vector<TextureSlot> textures)
  : m_fragmentShader(std::move(fragmentShader))
  , m_textures(std::move(textures))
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
// Borrow the ordered texture slots for the lifetime of the material.
//
//--------------------------------------------
std::span<const TextureSlot> Material::GetTextures() const noexcept
{
  return m_textures;
}

//--------------------------------------------
//
// Read the complete UTF-8 document and validate all asset references.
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
  std::vector<TextureSlot> textures;
  const auto entries = document.find("textures");
  if (entries != document.end())
  {
    if (!entries->is_array())
    {
      Log(LogMessageType::Error, "Expected a texture array in ", materialPath);
      return {};
    }

    for (const nlohmann::json & entry : *entries)
    {
      const auto role = entry.find("slot");
      const auto image = entry.find("path");
      if (role == entry.end() || (*role != "diffuse" && *role != "normal") ||
          image == entry.end() || !image->is_string())
      {
        Log(LogMessageType::Error, "Invalid texture slot or path in ", materialPath);
        return {};
      }

      const TextureSemantic semantic = *role == "diffuse" ? TextureSemantic::Diffuse
                                                          : TextureSemantic::Normal;
      if (std::ranges::find(textures, semantic, &TextureSlot::semantic) != textures.end())
      {
        Log(LogMessageType::Error, "Duplicate texture slot in ", materialPath);
        return {};
      }
      const std::string & pictureName = image->get_ref<const std::string &>();
      const std::filesystem::path picturePath(
        std::u8string(pictureName.begin(), pictureName.end()));
      Asset picture = GetAssetsRegistry().GetAsset(picturePath);
      if (pictureName.empty() || !picture || picture.GetType() != AssetTypes::Picture)
      {
        Log(LogMessageType::Error, "Unknown picture ", picturePath, " in material ", materialPath);
        return {};
      }

      SamplerDesc sampler;
      const auto settings = entry.find("sampler");
      if (settings != entry.end())
      {
        if (!settings->is_object())
        {
          Log(LogMessageType::Error, "Expected a sampler object in ", materialPath);
          return {};
        }
        for (const auto & [key, value] : settings->items())
        {
          if ((key == "minFilter" || key == "magFilter") &&
              (value == "nearest" || value == "linear"))
          {
            TextureFilter & filter = key == "minFilter" ? sampler.minFilter : sampler.magFilter;
            filter = value == "nearest" ? TextureFilter::Nearest : TextureFilter::Linear;
          }
          else if ((key == "wrapU" || key == "wrapV") &&
                   (value == "repeat" || value == "mirroredRepeat" || value == "clampToEdge"))
          {
            TextureWrap & wrap = key == "wrapU" ? sampler.wrapU : sampler.wrapV;
            wrap = value == "repeat"         ? TextureWrap::Repeat
                 : value == "mirroredRepeat" ? TextureWrap::MirroredRepeat
                                             : TextureWrap::ClampToEdge;
          }
          else
          {
            Log(LogMessageType::Error, "Invalid sampler setting ", key, " in ", materialPath);
            return {};
          }
        }
      }
      textures.push_back({semantic, std::move(picture), sampler});
    }
  }
  return std::shared_ptr<Material>(new Material(shader, std::move(textures)));
}

//--------------------------------------------
//
// Escape non-ASCII characters so the text stream's locale cannot change the path.
//
//--------------------------------------------
void Material::WriteText(ITextFileWriter & stream, const Material & material)
{
  const std::u8string shader = material.m_fragmentShader.GetPath().generic_u8string();
  nlohmann::json document = {{"fragmentShader", std::string(shader.begin(), shader.end())}};
  const auto filterName = [](TextureFilter filter)
  {
    return filter == TextureFilter::Nearest ? "nearest" : "linear";
  };
  const auto wrapName = [](TextureWrap wrap)
  {
    return wrap == TextureWrap::Repeat         ? "repeat"
         : wrap == TextureWrap::MirroredRepeat ? "mirroredRepeat"
                                               : "clampToEdge";
  };
  for (const TextureSlot & slot : material.GetTextures())
  {
    const std::u8string path = slot.picture.GetPath().generic_u8string();
    document["textures"].push_back(
      {{"slot", slot.semantic == TextureSemantic::Diffuse ? "diffuse" : "normal"},
       {"path", std::string(path.begin(), path.end())},
       {"sampler",
        {{"minFilter", filterName(slot.sampler.minFilter)},
         {"magFilter", filterName(slot.sampler.magFilter)},
         {"wrapU", wrapName(slot.sampler.wrapU)},
         {"wrapV", wrapName(slot.sampler.wrapV)}}}});
  }
  const std::string text = document.dump(-1, ' ', true /*ensure_ascii*/);
  stream.WriteLine(std::wstring(text.begin(), text.end()));
}
} // namespace GameFramework
