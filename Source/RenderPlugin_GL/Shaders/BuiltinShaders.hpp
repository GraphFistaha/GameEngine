#pragma once

#include <Assets/AssetsRegistry.hpp>

namespace RenderPluginGL::BuiltinShaders
{
inline const GameFramework::Uuid BackgroundVertex =
  GameFramework::Uuid::MakeFromString("2e0b95ca-c19a-427b-b158-294555bc8cba").value();
inline const GameFramework::Uuid BackgroundFragment =
  GameFramework::Uuid::MakeFromString("21c9ec54-e3a3-412d-9c3e-2a73bbd23959").value();
inline const GameFramework::Uuid RectangleVertex =
  GameFramework::Uuid::MakeFromString("47041f27-0ccb-4f68-be8b-7292feab86bf").value();
inline const GameFramework::Uuid CubeVertex =
  GameFramework::Uuid::MakeFromString("e30d988c-3dcb-4147-81f6-20a3096ad518").value();
inline const GameFramework::Uuid FallbackFragment =
  GameFramework::Uuid::MakeFromString("57992810-98fa-46bb-a077-214a961adfda").value();

/// Return a copy so pipeline construction never borrows registry storage.
inline GameFramework::Asset Get(const GameFramework::Uuid & uuid)
{
  return GameFramework::GetAssetsRegistry().GetAsset(uuid);
}
} // namespace RenderPluginGL::BuiltinShaders
