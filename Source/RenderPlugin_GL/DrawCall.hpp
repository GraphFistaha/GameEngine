//=========================================
/// \file DrawCall.hpp
/// \brief Indexed command layout and borrowed object data.
//=========================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

#include <Game/Math.hpp>

namespace RenderPluginGL
{
/// Binary layout consumed by glMultiDrawElementsIndirect.
struct MultiDrawElementsCommand
{
  uint32_t count;
  uint32_t instanceCount;
  uint32_t firstIndex;
  int32_t baseVertex;
  uint32_t baseInstance;
};

static_assert(std::is_standard_layout_v<MultiDrawElementsCommand>);
static_assert(sizeof(MultiDrawElementsCommand) == 20);
static_assert(offsetof(MultiDrawElementsCommand, count) == 0);
static_assert(offsetof(MultiDrawElementsCommand, instanceCount) == 4);
static_assert(offsetof(MultiDrawElementsCommand, firstIndex) == 8);
static_assert(offsetof(MultiDrawElementsCommand, baseVertex) == 12);
static_assert(offsetof(MultiDrawElementsCommand, baseInstance) == 16);

/// Borrows transforms until the geometry group is modified or cleared.
struct DrawCall
{
  MultiDrawElementsCommand command;
  std::span<const GameFramework::Mat4f> transforms;
};
} // namespace RenderPluginGL
