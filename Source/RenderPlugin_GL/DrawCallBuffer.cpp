//=========================================
/// \file DrawCallBuffer.cpp
/// \brief Packs scene transformations and indexed draws into shared OpenGL buffers.
//=========================================
#include "DrawCallBuffer.hpp"

#include <algorithm>
#include <cstdio>
#include <limits>
#include <type_traits>

namespace RenderPluginGL
{
using GameFramework::Mat4f;

// std430 mat4 arrays contain four tightly packed columns per matrix.
static_assert(std::is_trivially_copyable_v<Mat4f>);
static_assert(std::is_standard_layout_v<Mat4f>);
static_assert(std::is_same_v<decltype(Mat4f::m), GLfloat[16]>);
static_assert(offsetof(Mat4f, m) == 0 && sizeof(Mat4f) == 64);

//--------------------------------------------
//
// Capture the device limits and acquire both buffer names from the current context.
//
//--------------------------------------------
DrawCallBuffer::DrawCallBuffer()
{
  GLint64 blockBytes = 0;
  glGetInteger64v(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, &blockBytes);
  m_maxObjectBytes =
    static_cast<std::size_t>(std::min<GLint64>(blockBytes, std::numeric_limits<GLsizeiptr>::max()));

  GLuint names[2]{};
  glGenBuffers(2, names);
  m_objectBuffer = names[0];
  m_commandBuffer = names[1];
}

//--------------------------------------------
//
// Release both names unless the device lost its context.
//
//--------------------------------------------
DrawCallBuffer::~DrawCallBuffer()
{
  if (m_objectBuffer || m_commandBuffer)
  {
    const GLuint names[]{m_objectBuffer, m_commandBuffer};
    glDeleteBuffers(2, names);
  }
}

//--------------------------------------------
//
// Drop names without touching the inactive context.
//
//--------------------------------------------
void DrawCallBuffer::Abandon() noexcept
{
  m_objectBuffer = 0;
  m_commandBuffer = 0;
}

//--------------------------------------------
//
// Reuse CPU and GPU allocations across frames.
//
//--------------------------------------------
void DrawCallBuffer::Clear() noexcept
{
  m_commands.clear();
  m_instances.clear();
}

//--------------------------------------------
//
// Assign the command's instance range while appending the group's transformations.
//
//--------------------------------------------
uint32_t DrawCallBuffer::AddDrawCall(MultiDrawElementsCommand command,
                                     std::span<const Mat4f> transforms,
                                     const MaterialData & material)
{
  // The shader adds two signed indices. Each command covers at least one matrix,
  // so this limit also bounds the command count and the smaller indirect buffer.
  const std::size_t maxObjects = std::min<std::size_t>(m_maxObjectBytes / sizeof(InstanceData),
                                                       std::numeric_limits<GLint>::max());
  if (transforms.empty() || transforms.size() > maxObjects - m_instances.size())
  {
    std::fprintf(stderr, "Invalid object count for the OpenGL scene buffer\n");
    return UINT32_MAX;
  }

  const uint32_t index = static_cast<uint32_t>(m_commands.size());
  command.baseInstance = static_cast<uint32_t>(m_instances.size());
  command.instanceCount = static_cast<uint32_t>(transforms.size());

  // Reserve first so an allocation failure cannot leave unreferenced matrices.
  if (m_commands.size() == m_commands.capacity())
  {
    m_commands.reserve(std::min(maxObjects, 2 * m_commands.size() + 1));
  }
  const std::size_t required = m_instances.size() + transforms.size();
  if (required > m_instances.capacity())
  {
    m_instances.reserve(std::min(maxObjects, std::max(required, 2 * m_instances.size())));
  }
  for (const Mat4f & transform : transforms)
  {
    m_instances.push_back({transform, material});
  }
  m_commands.push_back(command);
  return index;
}

//--------------------------------------------
//
// Transfer the two packed arrays once each, retaining storage on smaller frames.
//
//--------------------------------------------
bool DrawCallBuffer::Upload()
{
  if (m_commands.empty())
  {
    return true;
  }

  const auto upload =
    [](GLenum target, GLuint buffer, const void * data, std::size_t bytes, std::size_t & capacity)
  {
    glBindBuffer(target, buffer);
    const GLsizeiptr size = static_cast<GLsizeiptr>(bytes);
    if (bytes > capacity)
    {
      glBufferData(target, size, data, GL_DYNAMIC_DRAW);
      GLint64 allocated = 0;
      glGetBufferParameteri64v(target, GL_BUFFER_SIZE, &allocated);
      if (allocated != size)
      {
        std::fprintf(stderr, "Cannot allocate OpenGL scene buffer storage\n");
        return false;
      }
      capacity = bytes;
    }
    else
    {
      glBufferSubData(target, 0, size, data);
    }
    return true;
  };

  return upload(GL_SHADER_STORAGE_BUFFER, m_objectBuffer, m_instances.data(),
                m_instances.size() * sizeof(InstanceData), m_objectCapacity) &&
         upload(GL_DRAW_INDIRECT_BUFFER, m_commandBuffer, m_commands.data(),
                m_commands.size() * sizeof(MultiDrawElementsCommand), m_commandCapacity);
}

//--------------------------------------------
//
// Match the object binding declared in Cube.vert and select the indirect command source.
//
//--------------------------------------------
void DrawCallBuffer::Bind() const
{
  glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_objectBuffer);
  glBindBuffer(GL_DRAW_INDIRECT_BUFFER, m_commandBuffer);
}
} // namespace RenderPluginGL
