//=========================================
/// \file    GLSLShader.cpp
/// \brief   Reads a single GLSL stage through the virtual file system.
//=========================================
#include "GLSLShader.hpp"

#include <span>
#include <utility>

#include <Files/FileManager.hpp>
#include <GameFramework.hpp>

namespace RenderPluginGL
{
//--------------------------------------------
//
// Store the stage and take ownership of the source buffer.
//
//--------------------------------------------
GLSLShader::GLSLShader(ShaderStage stage, std::string source)
  : m_stage(stage)
  , m_source(std::move(source))
{
}

//--------------------------------------------
//
// Resolve the final extension and read the complete virtual file.
//
//--------------------------------------------
std::unique_ptr<GLSLShader> GLSLShader::ReadText(const std::filesystem::path & path)
{
  const std::filesystem::path extension = path.extension();
  ShaderStage stage;
  if (extension == ".vert")
  {
    stage = ShaderStage::Vertex;
  }
  else if (extension == ".frag")
  {
    stage = ShaderStage::Fragment;
  }
  else if (extension == ".geom")
  {
    stage = ShaderStage::Geometry;
  }
  else
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Unsupported GLSL stage: ", path);
    return {};
  }

  const GameFramework::BinaryFileReaderUPtr file =
    GameFramework::GetFileManager().OpenReadBinary(path);
  if (!file)
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Missing GLSL source: ", path);
    return {};
  }

  std::string source(file->Size(), '\0');
  if (file->Read(std::as_writable_bytes(std::span(source))) != source.size() ||
      source.find('\0') != std::string::npos)
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Invalid GLSL source: ", path);
    return {};
  }
  if (source.starts_with("\xEF\xBB\xBF"))
  {
    source.erase(0, 3);
  }
  if (source.empty())
  {
    GameFramework::Log(GameFramework::LogMessageType::Error, "Empty GLSL source: ", path);
    return {};
  }
  return std::unique_ptr<GLSLShader>(new GLSLShader(stage, std::move(source)));
}

//--------------------------------------------
//
// Return the stage selected during loading.
//
//--------------------------------------------
ShaderStage GLSLShader::GetStage() const noexcept
{
  return m_stage;
}

//--------------------------------------------
//
// Expose the source without copying it.
//
//--------------------------------------------
std::string_view GLSLShader::GetSource() const noexcept
{
  return m_source;
}
} // namespace RenderPluginGL
