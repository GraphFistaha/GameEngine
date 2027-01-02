//=========================================
/// \file    AssetTypes.hpp
/// \brief   Declares shared asset categories.
//=========================================
#pragma once

#include <Utility/StringId.hpp>

namespace GameFramework
{
using AssetType = StringId;

namespace AssetTypes
{
inline constexpr AssetType Unknown{};
inline const AssetType Text{"Text"};
inline const AssetType Config{"Config"};
inline const AssetType Picture{"Picture"};
inline const AssetType Audio{"Audio"};
inline const AssetType ShaderSource{"ShaderSource"};
inline const AssetType ShaderBinary{"ShaderBinary"};
inline const AssetType ShaderInclude{"ShaderInclude"};
inline const AssetType Material{"Material"};
} // namespace AssetTypes
} // namespace GameFramework
