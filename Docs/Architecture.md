# Engine architecture and module boundaries

`GameFramework` defines the contracts that the launcher and plugins share. The launcher composes those plugins at runtime. Start with the shared interface for a behavior, then follow its implementation in the owning module. [Framework header](../Source/GameFramework/GameFramework.hpp) · [Shared interfaces](../Source/GameFramework/PluginInterfaces)

| Component | Owns | Start reading |
| --- | --- | --- |
| `GameFramework` | Plugin loading contracts, input processing, timing, signals, queued tasks, virtual files, asset metadata and cache interfaces, and game-facing scene and primitive types. | [GameFramework.hpp](../Source/GameFramework/GameFramework.hpp) |
| `Assets` | Concrete materials, JSON serialization and shared material caching. | [Assets.hpp](../Source/Assets/Assets.hpp) · [Material guide](Materials.md) |
| `Launcher` | Cache registration, plugin composition, the main loop, and the lifetime of each output's window, input controller, and screen device. | [main.cpp](../Source/Launcher/main.cpp) |
| `GlfwWindowPlugin` | Native window creation, event polling, and platform input. The window implementation supplies the context operations needed by the OpenGL renderer. | [GlfwWindow.cpp](../Source/GlfwWindowPlugin/GlfwWindow.cpp) · [GlfwInstance.cpp](../Source/GlfwWindowPlugin/GlfwInstance.cpp) |
| `RenderPlugin_GL` | Screen devices, per-window scenes and pipelines, direct OpenGL calls through GLAD, and built-in shaders. | [ScreenDevice.cpp](../Source/RenderPlugin_GL/ScreenDevice.cpp) · [OpenGL implementation](Render/OpenGLImplementation.md) |
| Game plugins | Game state, output descriptions, input bindings and handlers, and scene submissions for each output. | [GamePlugin.hpp](../Source/GameFramework/PluginInterfaces/GamePlugin.hpp) · [Examples](../Examples) |

## Follow the interfaces

- **Game to launcher.** `GamePlugin` describes its outputs with `ProtoWindow` values and provides `Tick()` and `Render(IDevice&)`. The launcher gives each render callback the device for one output. [GamePlugin.hpp](../Source/GameFramework/PluginInterfaces/GamePlugin.hpp)
- **Window to renderer.** The window plugin creates an `IWindow`. The launcher passes it to `RenderPlugin::CreateScreenDevice()`, owns the resulting `IScreenDevice`, and forwards resize notifications. Platform-specific window calls stay inside the window plugin. [WindowsPlugin.hpp](../Source/GameFramework/PluginInterfaces/WindowsPlugin.hpp) · [RenderPlugin.hpp](../Source/GameFramework/PluginInterfaces/RenderPlugin.hpp)
- **Game to renderer.** Games acquire scenes from `IDevice` and submit framework cameras and primitives. The renderer owns the graphics API objects and decides how to draw those submissions. [2D scene interface](../Source/GameFramework/Render/Scene2d.hpp) · [3D scene interface](../Source/GameFramework/Render/Scene3d.hpp)
- **Input to game.** Each window exposes an `InputBackend`. Its framework controller evaluates the game's bindings and publishes game actions to the launcher-owned queue. [InputBackend.hpp](../Source/GameFramework/Input/InputBackend.hpp) · [Input guide](Input.md)
- **Asset metadata to file stream.** The asset registry identifies the resource and supplies its virtual path. A loader passes that path to the file manager to open a stream from the mounted storage. [Assets and caches](Assets.md) · [Virtual file system](VirtualFileSystem.md)

Follow [Plugin loading and main loop](RuntimeLifecycle.md) for callback order and object lifetimes. See [AGENTS.md](../AGENTS.md) before changing a public interface, factory signature, or plugin ABI.
