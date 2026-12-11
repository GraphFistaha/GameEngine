# OpenGL rendering

`RenderPlugin_GL` is a sibling of `RenderPlugin_RHI`. The launcher selects the renderer through its existing third plugin argument. The GL backend implements the same screen device and scene interfaces, targets OpenGL 3.3 core, and ships its own desktop GLSL shaders.

## Window and context setup

GLFW needs the context requirements before it creates a window. The launcher loads the plugins first and negotiates window creation through the optional interfaces in [OpenGLContext.hpp](../../Source/GameFramework/PluginInterfaces/OpenGLContext.hpp).

| Interface | Responsibility |
| --- | --- |
| `IOpenGLContextRequirements` | The renderer requests an OpenGL 3.3 core context and a 24-bit depth buffer. |
| `IOpenGLWindowFactory` | The window plugin accepts the request and sets GLFW creation hints per window. |
| `IOpenGLContext` | The window can make its context current, resolve entry points, report framebuffer dimensions in pixels, and swap buffers. |

The launcher reports an incompatible window plugin before creating windows. Device creation reports a failure if the context cannot be activated or loaded, or if it fails the version or profile check. RHI continues through `GLFW_NO_API` and the existing native surface handoff. The plugin factories and existing plugin virtual tables were preserved.

## GLAD and ownership

The initial renderer used a handwritten function table. GLEW was considered because it removes the handwritten loader and exposes direct `gl*` calls. GLAD 2 was chosen because its multi-context mode generates a separate dispatch table for each OpenGL context.

Each [screen device](../../Source/RenderPlugin_GL/ScreenDevice.cpp) makes its window's context current and fills a `GladGLContext` using `gladLoadGLContextUserPtr()`. The loader delegates function resolution to GLFW through `IOpenGLContext::GetProcAddress()`. GLAD is a private, static dependency of the renderer.

| Object | Owner and lifetime |
| --- | --- |
| Native OpenGL context | The GLFW window owns it. |
| `GladGLContext` dispatch table | The screen device stores it by value. |
| Scenes | The screen device owns one 2D scene and one 3D scene. |
| Programs and VAOs | Each scene owns its pipelines. Each pipeline owns one linked program and one VAO and borrows the dispatch table. |

Objects can borrow the same dispatch table within the screen device's lifetime. A `shared_ptr` would extend the lifetime of the table, but GL calls still require a live, current native context on the calling thread. If a future object or queued task can outlive the device, its lifetime and cleanup need to be tied to the native context.

Today each output has an independent OpenGL context. If GLFW resource sharing is added, each window will still have its own context and dispatch table, even when the tables contain identical addresses. Shareable resources such as textures and buffers can then be shared across contexts. VAOs remain context-local.

### Conan options

These options control the GLAD source Conan generates. At runtime, the loader fills the generated table with entry points from the current context.

| Option | Reason |
| --- | --- |
| `shared=False` | Links GLAD statically into the renderer. The pinned recipe already defaults to this. |
| `gl_profile=core` | Generates the core-profile API. |
| `gl_version=3.3` | Matches the renderer baseline. The pinned recipe already defaults to 3.3. |
| `multicontext=True` | Generates the per-context dispatch table and loading API. |
| `no_loader=True` | Omits GLAD's built-in platform loader because GLFW resolves the functions. |
| `extensions=GL_KHR_debug,GL_ARB_bindless_texture` | Generates debug and bindless texture entry points. Bindless textures are selected at runtime when supported. |
| `debug_layer=False` | Disables GLAD's call wrappers, which are incompatible with multi-context mode. The recipe otherwise enables them in Debug builds. |

All seven options remain explicit in [conanfile.txt](../../conanfile.txt). Debug builds register a driver debug callback when the current context supports it and GLAD loads the callback entry point.

## Frame lifecycle

1. `BeginFrame()` queries framebuffer dimensions in pixels. It skips a zero-sized framebuffer or a context that cannot be made current. On success it starts a fresh submission and updates the viewport and device aspect ratio.
2. The game acquires 2D and 3D scenes through the framework interfaces. The GL scene wrappers record background, rectangle, camera, and cube data on the CPU.
3. `EndFrame()` clears the default framebuffer, hands drawing to `Scene2D` and then `Scene3D`, and swaps the window's buffers. Each scene selects and orders its own pipelines.
4. The launcher destroys screen devices before their windows. Each device activates its context before scene and pipeline teardown. If activation fails, the pipelines discard their GL handles and window destruction reclaims the resources.

GPU calls run on the launcher thread. Windows render one at a time with the appropriate context current.

## Scenes and pipelines

| Scene | Pipelines and draw order |
| --- | --- |
| `Scene2D` | Draws the background with `BackgroundPipeline` and then the submitted rectangles with `Rect2DPipeline`. |
| `Scene3D` | Prepares view and projection matrices once per frame, then draws cubes in submission order. It owns a default `CubePipeline` and creates an additional cube pipeline for each material used. |

The scene objects persist across frames. The framework scene handles record into those objects for the current frame. The scenes, submissions, and concrete pipelines have separate files grouped under Render2D and Render3D. The 3D scene remaps zero-to-one projection depth to the OpenGL 3.3 clip range before passing matrices to its pipelines.

Each pipeline owns its VAO and its drawing state. The current primitives generate their geometry in their vertex shaders. If 3D gains multiple passes that draw the same cached geometry, geometry ownership can move into a dedicated cache shared by the affected pipelines.

## Shaders, materials, and reload

The renderer owns its desktop GLSL background, rectangle, cube, and fallback shaders under [Assets/Shaders](../../Source/RenderPlugin_GL/Assets/Shaders). The install stages them in `Bin/RenderPluginGLData/Shaders`. The OpenGL driver compiles these sources.

Game materials use JSON and keep their existing UUIDs. The [material format](TexturePalette.md#material-files) describes shader and optional texture settings. The GL backend resolves a material reference such as `Shaders/Cube2.frag` to `Shaders/Cube2.gl.frag` through the framework file manager. `Hello3D` ships dedicated OpenGL fragment shaders in the data directory beside its game plugin. A missing GL variant or first compilation failure logs a diagnostic and uses the GL fallback program.

Each concrete pipeline directly owns its VAO and [Program](../../Source/RenderPlugin_GL/Program.hpp). `Program::AttachShader()` infers a stage from the file extension, queues the source, and returns the builder for chaining. `Program::Link()` compiles those stages and links them, and consumes the queued source text on success or failure. Temporary GL shader objects are released after linking. Concrete pipelines choose the shaders and bind their own uniforms.

Each pipeline initializes and links its shaders during construction. The screen device coalesces `Refresh()` requests to at most one check every 250 milliseconds and forwards them through the scenes once its context is current. Pipeline `Invalidate()` calls `InitShaders()` again. Each initialization builds a new program. A successful reload replaces the current program, and a failed reload leaves the last working program in use. When a custom cube pipeline has never linked, `Scene3D` draws that cube through its default pipeline.

## Build and verification

Follow the repository's [build instructions](../../README.md) to install Conan dependencies, configure, build, and stage the targets. If the build directory predates the GLAD dependency, rerun Conan before configuring. Run the installed examples from `Bin`.

```powershell
.\Launcher.exe .\Examples\SimpleGame .\GlfwWindowPlugin .\RenderPlugin_GL
.\Launcher.exe .\Examples\Hello3D .\GlfwWindowPlugin .\RenderPlugin_GL
```

The Windows Debug framework suite passed 19 assertions in 8 cases during the original integration. After the GLAD change, the installed binaries passed the two-window rendering, resize, minimize and restore, and shutdown checks. The `Hello3D` material changed on reload, retained its last working appearance after an intentional compile error, and recovered after shader repair. Its starting camera was moved during integration so the cubes are visible at launch. Both RHI examples launched and exited, with Vulkan render-pass and subpass validation errors also observed before the GLAD migration.

After the scene and pipeline refactor, the installed Windows Debug examples passed the two-window and shader reload checks again. With the custom GL shader missing, both cubes rendered through the default pipeline. The RHI examples still launched and exited.

High-DPI behavior and unsupported-context handling were not exercised on the validation machine. MSAA parity is deferred. Resource sharing between windows is a potential extension.

The implementation landed as separate commits for context negotiation, 2D rendering, 3D rendering, and the `Hello3D` assets. The GLAD migration followed in commit `3c978bb`.

## Texture assets

See [texture palettes](TexturePalette.md) for decoded asset ownership, per-context storage, and the Hello3D textured material.
