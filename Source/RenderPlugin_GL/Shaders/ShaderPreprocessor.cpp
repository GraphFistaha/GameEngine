//=========================================
/// \file ShaderPreprocessor.cpp
/// \brief Expands virtual GLSL includes and injects stage-local defines.
//=========================================
#include "ShaderPreprocessor.hpp"

#include <span>
#include <unordered_set>

#include <Files/FileManager.hpp>
#include <GameFramework.hpp>

namespace
{
using namespace GameFramework;
using Paths = std::unordered_set<std::filesystem::path>;

//--------------------------------------------
//
// Read an include without requiring a stage extension or an asset UUID.
//
//--------------------------------------------
std::string ReadInclude(const std::filesystem::path & path)
{
  const BinaryFileReaderUPtr file = GetFileManager().OpenReadBinary(path);
  if (!file)
  {
    return {};
  }
  std::string text(file->Size(), '\0');
  if (file->Read(std::as_writable_bytes(std::span(text))) != text.size() ||
      text.find('\0') != std::string::npos)
  {
    return {};
  }
  if (text.starts_with("\xEF\xBB\xBF"))
  {
    text.erase(0, 3);
  }
  return text;
}

//--------------------------------------------
//
// Mask comments for directive recognition while retaining original byte offsets.
//
//--------------------------------------------
void MaskComments(std::string & line, bool & inComment)
{
  std::size_t pos = 0;
  while (pos < line.size())
  {
    if (!inComment)
    {
      pos = line.find('/', pos);
      if (pos == std::string::npos || pos + 1 == line.size())
      {
        break;
      }
      if (line[pos + 1] == '/')
      {
        line.resize(pos);
        break;
      }
      if (line[pos + 1] != '*')
      {
        ++pos;
        continue;
      }
      line[pos++] = ' ';
      line[pos++] = ' ';
      inComment = true;
    }
    const std::size_t end = line.find("*/", pos);
    inComment = end == std::string::npos;
    const std::size_t next = inComment ? line.size() : end + 2;
    line.replace(pos, next - pos, next - pos, ' ');
    pos = next;
  }
}

//--------------------------------------------
//
// Consume one identifier, including digits only after its first character.
//
//--------------------------------------------
std::string_view Identifier(std::string_view text)
{
  constexpr std::string_view characters =
    "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
  if (text.empty() || characters.substr(10).find(text.front()) == std::string_view::npos)
  {
    return {};
  }
  return text.substr(0, text.find_first_not_of(characters));
}

//--------------------------------------------
//
// Expand directives in source order. The driver handles all GLSL conditionals.
//
//--------------------------------------------
bool Expand(const std::filesystem::path & path, std::string_view source, Paths & included,
            std::string & output, std::string_view defines)
{
  constexpr std::string_view spaces = " \t\r\v\f";
  const std::size_t fileId = included.size() - 1;
  bool inComment = false;
  std::string masked;
  for (std::size_t number = 1; !source.empty(); ++number)
  {
    const std::size_t end = source.find('\n');
    const std::string_view line = source.substr(0, end == std::string::npos ? end : end + 1);
    source.remove_prefix(line.size());
    masked.assign(line);
    MaskComments(masked, inComment);
    const std::size_t first = masked.find_first_not_of(spaces);
    const bool directive = first < masked.size() && masked[first] == '#';
    const std::size_t start = directive ? masked.find_first_not_of(spaces, first + 1)
                                        : std::string::npos;
    const std::string_view word = start == std::string::npos
                                  ? std::string_view{}
                                  : Identifier(std::string_view(masked).substr(start));
    if (word == "version" && fileId != 0)
    {
      Log(LogMessageType::Error, path, ":", number, ": #version in GLSL include");
      return false;
    }

    if (!defines.empty() && word == "version")
    {
      // Keep a trailing multiline comment from swallowing the generated directives.
      const std::size_t split = inComment ? masked.find_last_not_of(" \t\r\n\v\f") + 1
                                          : line.size();
      output.append(line.substr(0, split));
      if (!output.ends_with('\n'))
      {
        output += '\n';
      }
      output += defines;
      output += "#line " + std::to_string(inComment ? number : number + 1) + "\n";
      output.append(line.substr(split));
      defines = {};
      continue;
    }

    if (word != "include")
    {
      output.append(line);
      continue;
    }

    const std::size_t open = masked.find_first_not_of(spaces, start + word.size());
    const std::size_t close = masked.find('>', open);
    if (open == std::string::npos || masked[open] != '<' || close == std::string::npos ||
        close == open + 1 ||
        masked.find_first_not_of(" \t\r\n\v\f", close + 1) != std::string::npos)
    {
      Log(LogMessageType::Error, path, ":", number, ": expected #include <virtual/path>");
      return false;
    }
    const std::filesystem::path child =
      std::filesystem::path(line.substr(open + 1, close - open - 1)).lexically_normal();
    output.append(line.substr(0, first));
    if (included.insert(child).second)
    {
      const std::string text = ReadInclude(child);
      if (text.empty())
      {
        Log(LogMessageType::Error, path, ":", number, ": cannot read GLSL include ", child);
        return false;
      }
      output += "#line 1 " + std::to_string(included.size() - 1) + "\n";
      if (!Expand(child, text, included, output, {}))
      {
        return false;
      }
      if (!output.ends_with('\n'))
      {
        output += '\n';
      }
      output += "#line " + std::to_string(number) + " " + std::to_string(fileId) + "\n";
    }
    output.append(line.substr(close + 1));
  }
  if (!defines.empty())
  {
    output.insert(0, "#line 1\n");
    output.insert(0, defines);
  }
  return true;
}
} // namespace

namespace RenderPluginGL
{
//--------------------------------------------
//
// Build each variant independently of the shared root source.
//
//--------------------------------------------
std::string PreprocessShader(const std::filesystem::path & path, std::string_view source,
                             std::initializer_list<std::string_view> compileArgs)
{
  std::string defines;
  std::unordered_set<std::string_view> names;
  for (const std::string_view name : compileArgs)
  {
    if (name.empty() || Identifier(name) != name)
    {
      GameFramework::Log(GameFramework::LogMessageType::Error, "Invalid GLSL define for ", path,
                         ": ", name);
      return {};
    }
    if (names.insert(name).second)
    {
      defines += "#define ";
      defines += name;
      defines += '\n';
    }
  }

  Paths included{path.lexically_normal()};
  std::string output;
  output.reserve(source.size() + defines.size());
  if (!Expand(path, source, included, output, defines))
  {
    return {};
  }
  return output;
}
} // namespace RenderPluginGL
