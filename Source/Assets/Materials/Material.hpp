//=========================================
/// \file    Material.hpp
/// \brief   A renderer-independent surface definition.
//=========================================
#pragma once

#include <Assets_def.h>

#include <filesystem>

#include <Assets/Asset.hpp>
#include <Files/FileStream.hpp>

namespace Assets
{
/// @brief A validated surface definition shared by rendering devices.
class ASSETS_API Material final : public GameFramework::IAssetData
{
public:
  /// @brief Returns the registered logical fragment shader path.
  const std::filesystem::path & GetFragmentShader() const & noexcept;

  /// @brief Serializes the logical shader reference as JSON.
  static void WriteText(GameFramework::ITextFileWriter & stream, const Material & material);

private:
  friend class MaterialCache;

  /// @brief Takes ownership of a shader path validated by the cache.
  explicit Material(std::filesystem::path fragmentShader);

  const std::filesystem::path m_fragmentShader;
};
} // namespace Assets
