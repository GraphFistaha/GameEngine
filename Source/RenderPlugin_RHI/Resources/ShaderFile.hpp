//=========================================
/// \file ShaderFile.hpp
/// \brief Declares a renderer asset and its readers.
/// \author GraphFistaha
//=========================================
#pragma once
#include <filesystem>
#include <memory>
#include <vector>

#include <Assets/Asset.hpp>
#include <Files/FileStream.hpp>

namespace RenderPlugin
{

/// precompiled shader spir-v file
class ShaderFile final : public GameFramework::IAssetData
{
public:
  ShaderFile() = default;
  ~ShaderFile() = default;
  std::filesystem::path GetPath() const noexcept { return m_path; }
  const std::vector<uint32_t> & GetSpirV() const & noexcept { return m_data; }

  virtual bool IsReadyToUse() const noexcept override;

public:
  /// Reads from the virtual file system and returns empty if the result is unusable.
  static std::shared_ptr<ShaderFile> Read(const std::filesystem::path & path);

  static size_t ReadBinary(GameFramework::IBinaryFileReader & stream, ShaderFile & file);

public:
  static size_t ReadText(GameFramework::ITextFileReader & stream, ShaderFile & result);

public: //Hashable
  size_t Hash() const noexcept;
  bool operator==(const ShaderFile & rhs) const noexcept;

private:
  friend struct ShadersCache;

  /// Reads from the virtual file system into a caller-owned result.
  static void ReadInto(const std::filesystem::path & path, ShaderFile & result);

  std::filesystem::path m_path;
  std::vector<uint32_t> m_data;
};

} // namespace RenderPlugin
