//=========================================
/// \file    Material.hpp
/// \brief   A renderer-independent surface definition.
//=========================================
#pragma once

#include <GameFramework_def.h>

#include <filesystem>
#include <memory>
#include <span>
#include <vector>

#include <Assets/Asset.hpp>
#include <Files/FileStream.hpp>
#include <Render/Textures/TextureSlot.hpp>

namespace GameFramework
{
/// @brief A validated surface definition shared by rendering devices.
class GAME_FRAMEWORK_API Material final : public IAssetData
{
public:
  /// Returns independent metadata for the logical shader.
  Asset GetFragmentShader() const;
  /// Borrows the validated texture slots for the material's lifetime.
  std::span<const TextureSlot> GetTextures() const noexcept;
  /// Reads a virtual JSON file and returns null for invalid settings or asset references.
  static std::shared_ptr<Material> ReadText(const std::filesystem::path & materialPath);

  /// Serializes the logical shader reference and texture slots as JSON.
  static void WriteText(ITextFileWriter & stream, const Material & material);

private:
  /// Takes ownership of the shader and texture slots validated by ReadText.
  Material(Asset fragmentShader, std::vector<TextureSlot> textures);

  const Asset m_fragmentShader;
  const std::vector<TextureSlot> m_textures;
};
} // namespace GameFramework
