//=========================================
/// \file    Material.hpp
/// \brief   A renderer-independent surface definition.
//=========================================
#pragma once

#include <GameFramework_def.h>

#include <filesystem>
#include <memory>

#include <Assets/Asset.hpp>
#include <Files/FileStream.hpp>

namespace GameFramework
{
/// @brief A validated surface definition shared by rendering devices.
class GAME_FRAMEWORK_API Material final : public IAssetData
{
public:
  /// Returns independent metadata for the logical shader.
  Asset GetFragmentShader() const;
  /// @brief Reads a virtual JSON file and returns null for an invalid material or shader reference.
  static std::shared_ptr<Material> ReadText(const std::filesystem::path & materialPath);

  /// @brief Serializes the logical shader reference as JSON.
  static void WriteText(ITextFileWriter & stream, const Material & material);

private:
  /// @brief Takes ownership of a shader asset validated by ReadText.
  explicit Material(Asset fragmentShader);

  const Asset m_fragmentShader;
};
} // namespace GameFramework
