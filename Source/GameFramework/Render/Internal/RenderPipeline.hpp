#pragma once

namespace GameFramework::Render
{
/// @brief Identifies a renderer-owned pipeline for resource binding.
class RenderPipeline
{
public:
  /// @brief Allows renderer implementations to be destroyed through the interface.
  virtual ~RenderPipeline() = default;
};
} // namespace GameFramework::Render
