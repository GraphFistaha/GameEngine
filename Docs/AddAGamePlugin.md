# How to add a game plugin

A game plugin is a shared library linked to `GameFramework`. It exports `CreateInstance()`, which returns a `GamePlugin` implementation. The launcher creates the requested windows and calls the game with an `IDevice` for each output that can render. [Game contract](../Source/GameFramework/PluginInterfaces/GamePlugin.hpp) · [SimpleGame source](../Examples/SimpleGame/dllmain.cpp)

## Create a minimal 2D game

1. Add an `Examples/MyGame` directory and register it with `add_subdirectory(MyGame)` in [Examples/CMakeLists.txt](../Examples/CMakeLists.txt). The top-level `BUILD_EXAMPLES` option controls this group.
2. Add the target and install rules below as `Examples/MyGame/CMakeLists.txt`. They follow the [SimpleGame target](../Examples/SimpleGame/CMakeLists.txt).

```cmake
add_library(MyGame SHARED dllmain.cpp)
target_link_libraries(MyGame PRIVATE GameFramework)

install(TARGETS MyGame
  RUNTIME DESTINATION Bin/Examples
  LIBRARY DESTINATION Lib/Examples
  ARCHIVE DESTINATION Lib/Examples
)
```

Add `Examples/MyGame/dllmain.cpp` with the game class and factory. Keep the factory signature and `PLUGIN_API` export macro used by the shared contract. [Plugin.hpp](../Source/GameFramework/Plugin/Plugin.hpp)

```cpp
#include <GameFramework.hpp>

class MyGame final : public GameFramework::GamePlugin
{
public:
  std::string GetGameName() const override { return "MyGame"; }

  std::vector<GameFramework::InputBinding> GetInputConfiguration() const override
  {
    return {};
  }

  std::vector<GameFramework::ProtoWindow> GetOutputConfiguration() const override
  {
    return {{1, "MyGame", 800, 600}};
  }

  void Tick(double) override {}

  void Render(GameFramework::IDevice & device) override
  {
    if (auto scene = device.AcquireScene2D())
    {
      scene->SetBackground({0.2f, 0.5f, 0.7f});
      scene->AddRect({-0.3f, -0.3f, 0.6f, 0.6f});
    }
  }
};

PLUGIN_API std::unique_ptr<GameFramework::IPluginInstance> CreateInstance(
  const GameFramework::IPluginLoader &)
{
  return std::make_unique<MyGame>();
}
```

Build and install using [Build, run, and validate](BuildAndValidation.md). On Windows, run from the installed `Bin` directory. Expect one window with a blue background and a rectangle.

```powershell
.\Launcher.exe .\Examples\MyGame .\GlfwWindowPlugin .\RenderPlugin_GL
```

## Add input, outputs, and game assets

Declare custom categories in your module?s `AssetTypes.hpp` and [register them](Assets.md#add-a-new-asset-type) before loading game data. For existing material and shader files use `Material` and `ShaderSource`.

- **Input.** Return `InputBinding` entries from `GetInputConfiguration()` and override the corresponding `OnAction()` overload. Both sample games bind Escape to an event that calls `GenerateSignal(GameSignal::Quit)`. `Hello3D` also handles movement and camera rotation. [Input guide](Input.md) · [Hello3D source](../Examples/Hello3D/dllmain.cpp)
- **Multiple outputs.** Return a `ProtoWindow` with a distinct ID for each output. `SimpleGame` branches on `device.GetOwnerId()` to draw different content in its two windows. Keep scene handles local to `Render()`. [SimpleGame source](../Examples/SimpleGame/dllmain.cpp)
- **Game assets.** Follow the [material guide](Materials.md) and `Hello3D` by staging the game's `Data` directory beside the installed Windows plugin, loading it with `GetAssetsRegistry().LoadDatabase()` relative to `loader.Path()`, and resolving material UUIDs from the registry. Include the `.assetList` manifest and any files it references. [Hello3D install rules](../Examples/Hello3D/CMakeLists.txt) · [Asset guide](Assets.md)
