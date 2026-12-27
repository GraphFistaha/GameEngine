//=========================================
/// \file    Material.hpp
/// \brief   A renderer-independent surface definition.
//=========================================
#pragma once

#include <Assets_def.h>

#include <filesystem>
#include <memory>

#include <Assets/Asset.hpp>
#include <Files/FileStream.hpp>

namespace Assets
{
/// @brief A validated surface definition shared by rendering devices.
class ASSETS_API Material final : public GameFramework::IAssetData
{
public:
  /// Returns independent metadata for the logical shader.
  GameFramework::Asset GetFragmentShaderAsset() const;
  /// Returns the logical path during migration of existing callers.
  std::filesystem::path GetFragmentShader() const;

  /// @brief Reads a virtual JSON file and returns null for an invalid material or shader reference.
  static std::shared_ptr<Material> ReadText(const std::filesystem::path & materialPath);

  /// @brief Serializes the logical shader reference as JSON.
  static void WriteText(GameFramework::ITextFileWriter & stream, const Material & material);

private:
  /// @brief Takes ownership of a shader asset validated by ReadText.
  explicit Material(GameFramework::Asset fragmentShader);

  const GameFramework::Asset m_fragmentShader;
};
} // namespace Assets
