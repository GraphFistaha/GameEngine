#pragma once

#include <GameFramework_def.h>

namespace GameFramework::Render
{
/// @brief Identifies a renderer-owned pipeline for resource binding.
class RenderPipeline
{
public:
  /// @brief Allows renderer implementations to be destroyed through the interface.
  virtual GAME_FRAMEWORK_API ~RenderPipeline();
};
} // namespace GameFramework::Render
