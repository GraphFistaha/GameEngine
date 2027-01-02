#pragma once
#include <Assets/AssetTypes.hpp>
namespace GameFramework::details
{
inline std::string_view AssetTypeToString(AssetType type) noexcept
{
  return type.GetString();
}
}
