# GameEngine development guide

GameEngine is a C++20 framework built with CMake and Conan 2. Games are shared libraries that link to `GameFramework` and are loaded at runtime by the engine's `Launcher` executable.

## Modules and boundaries

| Path | Responsibility |
| --- | --- |
| `Source/GameFramework/` | Shared framework and public contracts. `GameFramework.hpp` is the umbrella header, and `PluginInterfaces/` defines the game, window, and renderer contracts. The framework also owns input bindings and queues, timing, signals, queued tasks, the virtual file system, the asset registry and cache abstractions, and game-facing scene and primitive types. |
| `Source/Launcher/` | Process entry point and composition of the three plugins. Owns the main loop, windows, input controllers, and per-window render devices. |
| `Source/GlfwWindowPlugin/` | GLFW window lifecycle, event polling, and platform input implementation. Supplies the native surface handles needed by the renderer. |
| `Source/RenderPlugin_RHI/` | Implements the framework's rendering interfaces. Owns the rendering context and implements screen devices, framebuffers, 2D and 3D scenes, primitive renderers, and material and shader caches. Built-in shaders and materials live under `Assets/`. |
| `Examples/` | Runnable game plugins. `SimpleGame` exercises 2D rendering, and `Hello3D` exercises 3D drawing, camera controls, and game-provided materials and shaders. |
| `Source/GameFramework/Tests/` | Catch2 tests for framework utilities, files, and assets. The executable target is `GameFramework_Tests`. |

The launcher, games, and platform plugins share the framework contracts. The launcher loads the three plugins through `LoadPlugin` and their exported `CreateInstance` factories. Keep those factory signatures, export macros, and interface lifetimes stable. Seek approval before changing a public framework API or plugin ABI. Keep GLFW in the window plugin and graphics library types and implementation details in the renderer. Preserve the existing native surface handoff at the window-to-renderer boundary.

## Runtime flow

1. `Launcher` takes the game, window, and render plugin paths in that order. It reads the game's output configuration and creates a window, an input controller, and a screen device for each configured output. Window resize callbacks forward to the corresponding screen device.
2. Each loop iteration updates time, polls window events, generates input events, calls the game's input handler, and drains queued framework tasks. The renderer then runs graphics resource cleanup and transfer processing.
3. For each device whose `BeginFrame` succeeds, the launcher calls the game's `Render` callback and ends the frame. Games work with framework device and scene interfaces. Inside the renderer, CPU-facing scene implementations feed renderer-side state and issue draw commands.
4. The launcher handles input configuration updates, render cache invalidation, and quit signals before calling the game's `Tick`. The current launcher performs this sequence on its main thread.

Use the framework's file manager, asset registry, and cache abstractions for asset changes. The renderer reads `RenderPluginData` relative to the working directory and mounts its shader cache relative to the renderer library. `Hello3D` reads `Hello3D_Data` beside its game library. Preserve those path relationships when changing asset installation or startup.

## Development principles

- Keep changes local to the responsible module. Prefer small components with clear responsibilities, composition, and simple interfaces. Reuse existing framework services and follow surrounding style.
- Use C++20, `GameFramework` for framework code, and the existing plugin namespaces for plugin implementation. Put translation-unit helpers in anonymous namespaces. Use `.hpp` with `#pragma once` for C++ headers and `.cpp` for implementations. Save project source and documentation as UTF-8 with BOM.
- Use RAII and make ownership explicit across plugin, window, and device lifetimes. Prefer unique ownership and use shared ownership where a lifetime contract requires it. Ensure plugin-created objects are destroyed before their libraries unload. Use `noexcept` for operations that cannot throw and leave state consistent on failure.
- Keep functions focused, prefer immutable locals where practical, and name constants that carry domain meaning. Use English Doxygen `@brief` comments to explain responsibility, ordering, ownership, or other contracts. Use the repository's `.clang-format` and `.clang-tidy` configuration and limit formatting changes to edited code.
- For rendering changes, check frame and resize behavior, resource lifetime through GPU completion, transfer visibility, and host synchronization. Use the renderer's resource cleanup and transfer mechanisms and the narrowest synchronization that satisfies the operation. State required GPU capabilities and how unsupported configurations are handled.
- Start by identifying the modules and contracts affected. For larger tasks, break the work into independently reviewable changes. Review code changes for correctness and style, and review rendering changes for GPU synchronization and performance.

## Build and validation

- The top-level CMake configure runs Conan using `conanfile.txt`. Select the build configuration for your generator. `BUILD_EXAMPLES` defaults to `ON`.
- Build the affected targets. For framework changes, build `GameFramework_Tests` and run the executable from the selected build configuration. The current framework `add_test` references the `GameFramework` library target, so direct execution is needed to validate the Catch2 suite.
- For rendering or integration changes, install the build to stage plugin binaries and assets. On Windows, run from the installed `Bin` directory, for example `.\Launcher.exe .\Examples\Hello3D .\GlfwWindowPlugin .\RenderPlugin_RHI`. Use `SimpleGame` for a 2D smoke test. These checks require a working window system, a compatible graphics driver, and the shader compiler used by the selected renderer. Enable graphics validation where available and investigate new validation messages.
- Report which checks ran and any missing prerequisites. Documentation-only changes can be checked against the source and build configuration.
