//=========================================
/// \file Material.hpp
/// \brief Declares a renderer asset and its readers.
/// \author GraphFistaha
//=========================================
#pragma once
#include <filesystem>
#include <memory>
#include <Assets/Asset.hpp>
#include <Files/FileManager.hpp>
#include <Resources/ShaderFile.hpp>

namespace RenderPlugin
{

struct Material : public GameFramework::IAssetData
{
  Material() = default;
  explicit Material(std::nullptr_t);

public:
  std::filesystem::path GetPath() const noexcept { return m_path; }
  const std::filesystem::path & GetFragmentShader() const & noexcept { return m_shaderPath; }

public:
  /// Reads from the virtual file system and returns empty if the result is unusable.
  static std::shared_ptr<Material> Read(const std::filesystem::path & path);

  static size_t ReadText(GameFramework::ITextFileReader & stream, Material & material);
  static void WriteText(GameFramework::ITextFileWriter & stream, const Material & material);

public:
  virtual bool IsReadyToUse() const noexcept override;

private:
  friend struct MaterialCache;

  /// Reads from the virtual file system into a caller-owned result.
  static void ReadInto(const std::filesystem::path & path, Material & result);

  std::filesystem::path m_path;
  std::filesystem::path m_shaderPath;
};

} // namespace RenderPlugin
