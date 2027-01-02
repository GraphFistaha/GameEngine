//=========================================
/// \file ShaderPreprocessor.hpp
/// \brief Assembly of one OpenGL shader stage.
//=========================================
#pragma once

#include <filesystem>
#include <initializer_list>
#include <string>
#include <string_view>

namespace RenderPluginGL
{
/// Expands virtual includes once per attachment and returns empty text on failure.
std::string PreprocessShader(const std::filesystem::path & path, std::string_view source,
                             std::initializer_list<std::string_view> compileArgs = {});
} // namespace RenderPluginGL
