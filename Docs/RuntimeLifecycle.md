# Plugin loading and main loop

The launcher owns startup, callback order, and shutdown. Its three arguments are the game, window, and renderer libraries, in that order. The current loop runs on the launcher thread. [Launcher](../Source/Launcher/main.cpp)

## Startup

The framework registers shared [asset categories](Assets.md#add-a-new-asset-type) when the registry initializes. Plugins register custom categories before loading their own databases. The game loads before the renderer, so game manifests can rely on shared shader categories from the framework.

1. The launcher calls `LoadPlugin()` for each library. The loader opens the library, calls its exported `CreateInstance(const IPluginLoader&)`, and owns the returned instance. `IPluginLoader::Path()` gives a plugin the directory containing its library. [Plugin.cpp](../Source/GameFramework/Plugin/Plugin.cpp)
2. The launcher checks the instances against `GamePlugin`, `WindowsPlugin`, and `RenderPlugin`. It also checks that the window plugin supports the OpenGL window factory when the renderer requests an OpenGL context. [Launcher](../Source/Launcher/main.cpp) · [OpenGL context interfaces](../Source/GameFramework/PluginInterfaces/OpenGLContext.hpp)
3. For each `ProtoWindow` returned by `GetOutputConfiguration()`, the launcher creates a window, an input controller, and a screen device. The window's resize callback forwards to that device. The window ID also lets the game identify the output in `Render()`. [GamePlugin.hpp](../Source/GameFramework/PluginInterfaces/GamePlugin.hpp) · [Renderer interfaces](../Source/GameFramework/PluginInterfaces/RenderPlugin.hpp)
4. The launcher connects all controllers and the game to the shared input queue, binds the game's signal queue, and schedules the initial input configuration update. It preloads registered materials through `GameFramework::MaterialCacheRegistration` before calling the renderer's `PreloadResources()` hook. The registration owner is constructed before plugin loading and destroyed after plugin teardown. [Launcher](../Source/Launcher/main.cpp)

## One loop iteration

| Order | Work on the launcher thread |
| --- | --- |
| 1 | Update the time manager, poll window events, and ask each input controller to generate actions. |
| 2 | Call the game's `ProcessInput()` to dispatch queued actions. Drain framework tasks with `GetAsyncWorker().DoTasks()`. |
| 3 | Call the renderer's `Tick()` hook. |
| 4 | Visit each screen device in output order. When `BeginFrame()` succeeds, call the game's `Render(IDevice&)` and then `EndFrame()`. |
| 5 | Drain game signals. A binding update rebuilds input processors, a render-cache invalidation calls `Refresh()` on each device, and a quit signal exits immediately. OpenGL retains its programs for the device lifetime. |
| 6 | Call the game's `Tick(deltaTime)` with elapsed time in seconds. |

Input callbacks can affect rendering in the same iteration because input is dispatched before rendering. Game state advanced in `Tick()` is available to the following iteration's render callback. Initial input bindings become active during the first signal drain, after its input phase. The framework task queue executes work on the thread that drains it. [Launcher](../Source/Launcher/main.cpp) · [Timing](../Source/GameFramework/Game/Time.cpp) · [Task queue](../Source/GameFramework/Game/Async.cpp)

## Shutdown

The loop exits before the next iteration when any window reports that it should close. A game can also generate a `Quit` signal. The launcher's local owners release input controllers first, screen devices second, and windows last. This keeps the window backend alive while a controller detaches and keeps the native context available during graphics cleanup. Each plugin loader destroys its instance before unloading the library. [Launcher](../Source/Launcher/main.cpp) · [InputController.cpp](../Source/GameFramework/Input/InputController.cpp) · [Plugin.cpp](../Source/GameFramework/Plugin/Plugin.cpp)

See [Rendering architecture and frame lifecycle](Render/Overview.md) for the per-output render sequence and [Input from GLFW to game actions](Input.md) for binding and event dispatch.
