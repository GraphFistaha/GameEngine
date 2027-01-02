# OpenGL rendering

`RenderPlugin_GL` is a sibling of `RenderPlugin_RHI`. The launcher selects the renderer through its existing third plugin argument. The GL backend implements the same screen device and scene interfaces, targets OpenGL 4.3 core, and ships its own desktop GLSL shaders.

See [OpenGL module implementation](OpenGLImplementation.md) for ownership, scene recording, and the draw sequence. [Rendering architecture and frame lifecycle](Overview.md) describes the shared renderer contracts.

## Window and context setup

GLFW needs the context requirements before it creates a window. The launcher loads the plugins first and negotiates window creation through the optional interfaces in [OpenGLContext.hpp](../../Source/GameFramework/PluginInterfaces/OpenGLContext.hpp).

| Interface | Responsibility |
| --- | --- |
| `IOpenGLContextRequirements` | The renderer requests an OpenGL 4.3 core context and a 24-bit depth buffer. |
| `IOpenGLWindowFactory` | The window plugin accepts the request and sets GLFW creation hints per window. |
| `IOpenGLContext` | The window can make its context current, resolve entry points, report framebuffer dimensions in pixels, and swap buffers. |

The launcher reports an incompatible window plugin before creating windows. GLFW requests the version specified by `OpenGLContextRequirements`. If context activation, function loading, or the core profile check fails, the `OpenGL` constructor throws `std::runtime_error` before scene construction. The launcher reports the startup error. RHI continues through `GLFW_NO_API` and the existing native surface handoff.

## GLAD and ownership

Renderer code includes [OpenGL.h](../../Source/RenderPlugin_GL/OpenGL.h) and calls standard functions such as `glClear` and `glDrawArrays`. Only this header includes GLAD. At configure time, [CMake](../../Source/RenderPlugin_GL/GenerateOpenGLAliases.cmake) reads GLAD's function pointer declarations and generates `OpenGLMembers.generated.inc` and `OpenGLAliases.generated.h` in the build tree. The first exposes the commands on `OpenGL`. The second maps calls such as `glClear(mask)` to `OpenGL::GetActiveOpenGL()->Clear(mask)`.

| Object | Owner and lifetime |
| --- | --- |
| Native OpenGL context | The GLFW window owns it. |
| GL entry points | Each screen device owns an `OpenGL` value member constructed before both scenes and destroyed after them. |
| Scenes | Each screen device owns its `Scene2D` and `Scene3D` by value. |
| Programs and VAOs | Each pipeline owns its program. The 2D pipelines own their VAOs and the cube geometry cache shares a VAO across cube pipelines. |

Each window's context has independent GL objects. The [OpenGL constructor](../../Source/RenderPlugin_GL/OpenGL.cpp) calls `gladLoadGLContextUserPtr()` once using the window's `GetProcAddress()`. On the launcher thread, `Activate()` makes the native context current and selects its existing table through the non-owning `OpenGL::s_active` pointer. Only issue GL calls after successful initialization or activation. Failed activation and destruction of the active instance clear the pointer. Destroying an inactive instance leaves the selection intact.

### Conan options

These options control the GLAD source Conan generates. At runtime, the loader initializes the generated entry points from the current context.

| Option | Reason |
| --- | --- |
| `shared=False` | Links GLAD statically into the renderer. The pinned recipe already defaults to this. |
| `gl_profile=core` | Generates the core-profile API. |
| `gl_version=4.3` | Enables shader storage and indexed multi-draw indirect. |
| `multicontext=True` | Generates a separate function table for each device. |
| `no_loader=True` | Omits GLAD's built-in platform loader because GLFW resolves the functions. |
| `extensions=GL_KHR_debug,GL_ARB_shader_draw_parameters,GL_ARB_bindless_texture` | Loads diagnostics, draw parameters and optional bindless sampling commands. |
| `debug_layer=False` | Disables GLAD call wrappers, which the recipe otherwise enables in Debug builds. |

All seven options remain explicit in [conanfile.txt](../../conanfile.txt). All builds register a driver error callback when the context supports KHR_debug or core debug output and the callback entry point resolves.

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
| `Scene3D` | Groups cube transforms by resolved pipeline and texture handles during submission. Each active pipeline binds once and uploads the view and projection matrices for its group. |

The scene objects persist across frames. The framework scene handles record into those objects for the current frame. The scenes, submissions, and concrete pipelines have separate files grouped under Render2D and Render3D. The 3D scene remaps zero-to-one projection depth to the OpenGL 4.3 clip range before passing matrices to its pipelines.

The 2D shaders generate vertices procedurally. The [3D draw path](OpenGLImplementation.md#opaque-cube-batching) uses persistent indexed geometry, a shared object SSBO and CPU-generated indirect commands. Device creation requires `GL_ARB_shader_draw_parameters` and at least one vertex-stage shader storage block.

## Shaders and materials

[Material textures](Textures.md) require `GL_ARB_bindless_texture`. Without it, the renderer logs a warning on scene creation and sends textured cubes to the magenta fallback. Shader-only materials and 2D rendering remain available.

The [cube vertex shader](../../Source/RenderPlugin_GL/Assets/Shaders/Cube.vert) and the background, rectangle and fallback shaders live under [Assets/Shaders](../../Source/RenderPlugin_GL/Assets/Shaders). The plugin registers their [manifest](../../Source/RenderPlugin_GL/Assets/.assetList) before device creation. Keep each UUID in sync with [BuiltinShaders.hpp](../../Source/RenderPlugin_GL/Shaders/BuiltinShaders.hpp). The install stages them in `Bin/RenderPluginGLData/Shaders`. The OpenGL driver compiles these sources.

Game materials use [JSON `.mat` files](../Materials.md) with a `fragmentShader` field. The GL backend resolves a material reference such as `Shaders/Cube2.frag` to `Shaders/Cube2.gl.frag` through the framework file manager. `Hello3D` ships dedicated OpenGL fragment shaders in the data directory beside its game plugin. A missing GL variant or first compilation failure logs a diagnostic and uses the GL fallback program.

Each concrete pipeline owns its [Program](../../Source/RenderPlugin_GL/Shaders/Program.h). Each attachment reads its own [GLSL source](../Assets.md#glsl-source-assets) and prepares an independent string for the driver. The file extension determines the stage. An invalid attachment fails the next `Link()`, which consumes all queued stages on success or failure.

### Includes and compile arguments

Pass an optional list of macro names to `AttachShader`. In this example only the fragment stage gets the two defines.

```cpp
program.AttachShader(vertexShader)
  .AttachShader(fragmentShader, {"USE_TEXTURE", "USE_LIGHTING"})
  .Link();
```

Each distinct identifier produces one valueless `#define` after the root `#version` directive, or at the start if the version is absent. Use `#ifdef` or `defined(...)` to test these flags. Assignments such as `USE_TEXTURE=1` are invalid.

```glsl
#version 430 core
#include <Shaders/Common/Lighting.glsl>

#ifdef USE_TEXTURE
uniform sampler2D diffuseTexture;
#endif
```

Use angle brackets with a complete [virtual path](../VirtualFileSystem.md), even in nested includes. Stage the file under a mounted directory. Included files need no manifest entry, UUID or stage extension. Keep `#version` in the root file only.

Keep includes outside conditional blocks. The renderer expands the first occurrence of each normalized path before the driver evaluates GLSL conditionals. An include inside a disabled branch still requires the file and suppresses later copies. Put conditional code inside the included file when needed.

### Pipeline lifetime

Each device owns its built-in pipelines. On first submission, `CubePipeline::Create` links the selected shader pair. Materials with the same resolved fragment path share the resulting pipeline on that device. OpenGL keeps these programs for the device's lifetime and ignores render-cache invalidation signals. Restart the launcher to pick up GLSL edits.

## Build and verification

Follow the repository's [build instructions](../../README.md) to install Conan dependencies, configure, build, and stage the targets. Rerun Conan before configuring if the build uses the previous GLAD configuration. Run the installed examples from `Bin`.

```powershell
.\Launcher.exe .\Examples\SimpleGame .\GlfwWindowPlugin .\RenderPlugin_GL
.\Launcher.exe .\Examples\Hello3D .\GlfwWindowPlugin .\RenderPlugin_GL
```

Use `SimpleGame` to check two-window rendering, resize, minimize, restore, and shutdown. Use `Hello3D` to check material rendering and the fallback program. When testing shader edits, restart the example after each change.

Graphics integration tests open real GLFW windows and construct `OpenGL` through the same path as the renderer. Run `ctest --preset debug -L graphics` on a graphics desktop or use `xvfb-run -a ctest --preset debug -L graphics` on Linux with Mesa and Xvfb.

The [context test](../../Source/RenderPlugin_GL/Tests/Test_Contexts.cpp) checks entry-point reuse, switching, failure recovery, independent GL state, and window recreation. The [program tests](../../Source/RenderPlugin_GL/Tests/Test_Programs.cpp) verify a real clear operation and replace selected functions after initialization to simulate shader failures and count resource deletions.
