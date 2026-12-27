//=========================================
/// \file CubeGeometryCache.hpp
/// \brief Persistent indexed cube mesh and per-material transformations.
//=========================================
#pragma once

#include <unordered_map>
#include <vector>

#include <GeometryCache.hpp>
#include <OpenGL.h>
#include <Render/Scene3d.hpp>

namespace RenderPluginGL
{
/// Owns one context's cube geometry and collects this frame's instances.
class CubeGeometryCache final
{
public:
  /// Uploads the indexed mesh on the current context.
  CubeGeometryCache();
  /// Releases the mesh on the owning context.
  ~CubeGeometryCache();
  /// Geometry has a single owner.
  CubeGeometryCache(const CubeGeometryCache &) = delete;
  /// GPU handles cannot be copied.
  CubeGeometryCache & operator=(const CubeGeometryCache &) = delete;

  /// Returns the installed shader matching the cube vertex layout.
  static std::filesystem::path GetVertexShaderPath();
  /// Clears instances while retaining group storage.
  void Clear() noexcept;
  /// Copies the transform into the resolved material group.
  void Push(MaterialGroup group, const GameFramework::Render::Cube & cube);
  /// Borrows the group until its next mutation, returning an empty span if absent.
  DrawCall GetDrawCommand(MaterialGroup group) const;
  /// Selects the mesh for indexed drawing.
  void Bind() const;
  /// Drops handles when the context cannot be activated.
  void Abandon() noexcept;

private:
  /// Releases allocated geometry handles, including after partial acquisition.
  void ReleaseBuffers() noexcept;

  std::unordered_map<MaterialGroup, std::vector<GameFramework::Mat4f>> m_transforms;
  GLuint m_vao = 0;
  GLuint m_vertexBuffer = 0;
  GLuint m_indexBuffer = 0;
  uint32_t m_indexCount = 0;
};

static_assert(GeometryCache<CubeGeometryCache, GameFramework::Render::Cube>);
} // namespace RenderPluginGL
