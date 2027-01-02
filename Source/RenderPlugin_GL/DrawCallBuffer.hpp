//=========================================
/// \file DrawCallBuffer.hpp
/// \brief Scene storage for instanced indirect rendering.
//=========================================
#pragma once

#include <vector>

#include <DrawCall.hpp>
#include <OpenGL.h>
#include <Textures/MaterialData.hpp>

namespace RenderPluginGL
{
/// Owns the current context's shared object and indirect buffers.
class DrawCallBuffer final
{
public:
  /// Acquires both buffers on the current context.
  DrawCallBuffer();
  /// Releases both buffers with the owning context active.
  ~DrawCallBuffer();
  /// GPU handles have one owner.
  DrawCallBuffer(const DrawCallBuffer &) = delete;
  /// GPU ownership cannot be copied.
  DrawCallBuffer & operator=(const DrawCallBuffer &) = delete;

  /// Resets staged data without shrinking storage.
  void Clear() noexcept;
  /// Copies a nonempty group, derives its instance range and returns its index or UINT32_MAX on rejection.
  uint32_t AddDrawCall(MultiDrawElementsCommand command,
                       std::span<const GameFramework::Mat4f> transforms,
                       const MaterialData & material = {});
  /// Publishes staged objects and commands to the GPU. Returns false if allocation fails.
  bool Upload();
  /// Selects the object SSBO and indirect buffer for drawing.
  void Bind() const;
  /// Discards handles after losing the context.
  void Abandon() noexcept;

private:
  std::vector<InstanceData> m_instances;
  std::vector<MultiDrawElementsCommand> m_commands;
  GLuint m_objectBuffer = 0;
  GLuint m_commandBuffer = 0;
  std::size_t m_objectCapacity = 0;
  std::size_t m_commandCapacity = 0;
  std::size_t m_maxObjectBytes = 0;
};
} // namespace RenderPluginGL
