# GameEngine overview

GameEngine is a C++20 framework for games packaged as shared libraries. A game describes its windows, handles input, updates game state, and submits drawing through `GameFramework`. The `Launcher` loads the game, window, and renderer plugins and runs their callbacks. [Framework header](../Source/GameFramework/GameFramework.hpp) · [Launcher](../Source/Launcher/main.cpp)

## Get oriented

| If you want to… | Start here |
| --- | --- |
| Find the right module or public interface | [Engine architecture and module boundaries](Architecture.md) |
| Build the engine, run tests, or launch an example | [Build, run, and validate](BuildAndValidation.md) |
| Find when a callback runs or who owns a runtime object | [Plugin loading and main loop](RuntimeLifecycle.md) |
| Create a game plugin | [How to add a game plugin](AddAGamePlugin.md) |
| Resolve a virtual path, mount a directory, or open a file stream | [Virtual file system](VirtualFileSystem.md) |
| Define a JSON material and attach it to a cube | [Materials](Materials.md) |
| Sample diffuse and normal maps in OpenGL | [Material textures](Render/Textures.md) |
| Compare and share textual identifiers | [StringId](StringId.md) |
| Look up an asset ID, load its data, or track cache ownership | [Assets and caches](Assets.md) |
| Follow one window from device setup to a presented frame | [Rendering architecture and frame lifecycle](Render/Overview.md) |
| Trace an OpenGL context, scene submission, or draw call | [OpenGL module implementation](Render/OpenGLImplementation.md) |
| Trace a key, mouse movement, or binding change | [Input from GLFW to game actions](Input.md) |

[`SimpleGame`](../Examples/SimpleGame/dllmain.cpp) shows how a single game draws different 2D content in two windows. [`Hello3D`](../Examples/Hello3D/dllmain.cpp) shows a camera, game-provided materials, and keyboard and mouse controls.

Read [AGENTS.md](../AGENTS.md) before changing the engine. It records contribution workflow, ownership boundaries, and the approval requirements for framework APIs and plugin ABI changes.
