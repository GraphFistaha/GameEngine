//=========================================
/// \file CubeGeometryCache.cpp
/// \brief Shares an indexed cube across material groups and frames.
//=========================================
#include "CubeGeometryCache.hpp"

#include <cstdio>
#include <iterator>

#include <GeometryCache.hpp>
#include <Render/Primitive3d/Cube.hpp>
#include <Shaders/BuiltinShaders.hpp>

namespace RenderPluginGL
{
using namespace GameFramework;

//--------------------------------------------
//
// Uploads the original cube corners and triangle winding once per context.
//
//--------------------------------------------
CubeGeometryCache::CubeGeometryCache()
{
  // Each face owns its four UV corners. Keep the original triangle winding.
  // clang-format off
  constexpr GLfloat positions[][5] = {
    {-0.5f,-0.5f,-0.5f, 1,1}, {-0.5f, 0.5f,-0.5f, 1,0}, { 0.5f, 0.5f,-0.5f, 0,0}, { 0.5f,-0.5f,-0.5f, 0,1},
    {-0.5f,-0.5f, 0.5f, 0,1}, { 0.5f,-0.5f, 0.5f, 1,1}, { 0.5f, 0.5f, 0.5f, 1,0}, {-0.5f, 0.5f, 0.5f, 0,0},
    {-0.5f,-0.5f,-0.5f, 0,1}, {-0.5f,-0.5f, 0.5f, 1,1}, {-0.5f, 0.5f, 0.5f, 1,0}, {-0.5f, 0.5f,-0.5f, 0,0},
    { 0.5f,-0.5f,-0.5f, 1,1}, { 0.5f, 0.5f,-0.5f, 1,0}, { 0.5f, 0.5f, 0.5f, 0,0}, { 0.5f,-0.5f, 0.5f, 0,1},
    {-0.5f, 0.5f,-0.5f, 0,0}, {-0.5f, 0.5f, 0.5f, 0,1}, { 0.5f, 0.5f, 0.5f, 1,1}, { 0.5f, 0.5f,-0.5f, 1,0},
    {-0.5f,-0.5f,-0.5f, 0,1}, { 0.5f,-0.5f,-0.5f, 1,1}, { 0.5f,-0.5f, 0.5f, 1,0}, {-0.5f,-0.5f, 0.5f, 0,0}
  };
  constexpr GLuint indices[] = {
    0,1,2, 0,2,3, 4,5,6, 4,6,7, 8,9,10, 8,10,11,
    12,13,14, 12,14,15, 16,17,18, 16,18,19, 20,21,22, 20,22,23
  };
  // clang-format on
  m_indexCount = static_cast<uint32_t>(std::size(indices));

  glGenVertexArrays(1, &m_vao);
  glGenBuffers(1, &m_vertexBuffer);
  glGenBuffers(1, &m_indexBuffer);

  GLint vertexBytes = 0;
  GLint indexBytes = 0;
  if (m_vao && m_vertexBuffer && m_indexBuffer)
  {
    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER, sizeof(positions), positions, GL_STATIC_DRAW);
    glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &vertexBytes);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(positions[0]), nullptr);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(positions[0]),
                          reinterpret_cast<void *>(3 * sizeof(GLfloat)));
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_indexBuffer);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &indexBytes);
  }
  if (vertexBytes != static_cast<GLint>(sizeof(positions)) ||
      indexBytes != static_cast<GLint>(sizeof(indices)))
  {
    ReleaseBuffers();
    m_indexCount = 0;
    std::fputs("Cannot create OpenGL cube geometry\n", stderr);
  }
}

//--------------------------------------------
//
// Releases resources while the owning context is current.
//
//--------------------------------------------
CubeGeometryCache::~CubeGeometryCache()
{
  ReleaseBuffers();
}

//--------------------------------------------
//
// Deletes any acquired objects, including after partial allocation.
//
//--------------------------------------------
void CubeGeometryCache::ReleaseBuffers() noexcept
{
  if (m_vao)
  {
    glDeleteVertexArrays(1, &m_vao);
  }
  if (m_vertexBuffer)
  {
    glDeleteBuffers(1, &m_vertexBuffer);
  }
  if (m_indexBuffer)
  {
    glDeleteBuffers(1, &m_indexBuffer);
  }
  Abandon();
}

//--------------------------------------------
//
// Discards handles that belong to an unavailable context.
//
//--------------------------------------------
void CubeGeometryCache::Abandon() noexcept
{
  m_vao = 0;
  m_vertexBuffer = 0;
  m_indexBuffer = 0;
}

//--------------------------------------------
//
// Supplies the shader matching the cube vertex layout.
//
//--------------------------------------------
Asset CubeGeometryCache::GetVertexShader()
{
  return BuiltinShaders::Get(BuiltinShaders::CubeVertex);
}

//--------------------------------------------
//
// Retains allocated storage for each group's next frame.
//
//--------------------------------------------
void CubeGeometryCache::Clear() noexcept
{
  for (auto & [group, transforms] : m_transforms)
  {
    transforms.clear();
  }
}

//--------------------------------------------
//
// Groups instances by pipeline as they arrive.
//
//--------------------------------------------
void CubeGeometryCache::Push(MaterialGroup group, const Render::Cube & cube)
{
  if (m_indexCount)
  {
    m_transforms[group].push_back(cube.GetTransform());
  }
}

//--------------------------------------------
//
// Borrows the group until its next mutation without inserting missing groups.
//
//--------------------------------------------
DrawCall CubeGeometryCache::GetDrawCommand(MaterialGroup group) const
{
  DrawCall draw{};
  draw.command.count = m_indexCount;
  const auto entry = m_transforms.find(group);
  if (entry != m_transforms.end())
  {
    draw.transforms = entry->second;
  }
  return draw;
}

//--------------------------------------------
//
// Selects the shared vertex layout and its index buffer.
//
//--------------------------------------------
void CubeGeometryCache::Bind() const
{
  glBindVertexArray(m_vao);
}
} // namespace RenderPluginGL
