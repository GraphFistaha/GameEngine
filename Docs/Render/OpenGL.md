# OpenGL rendering

`RenderPlugin_GL` is a sibling of `RenderPlugin_RHI`. The launcher selects the renderer through its existing third plugin argument. The GL backend implements the same screen device and scene interfaces, targets OpenGL 3.3 core, and ships its own desktop GLSL shaders.

See [OpenGL module implementation](OpenGLImplementation.md) for ownership, scene recording, and the draw sequence. [Rendering architecture and frame lifecycle](Overview.md) describes the shared renderer contracts.

## Window and context setup

GLFW needs the context requirements before it creates a window. The launcher loads the plugins first and negotiates window creation through the optional interfaces in [OpenGLContext.hpp](../../Source/GameFramework/PluginInterfaces/OpenGLContext.hpp).

| Interface | Responsibility |
| --- | --- |
| `IOpenGLContextRequirements` | The renderer requests an OpenGL 3.3 core context and a 24-bit depth buffer. |
| `IOpenGLWindowFactory` | The window plugin accepts the request and sets GLFW creation hints per window. |
| `IOpenGLContext` | The window can make its context current, resolve entry points, report framebuffer dimensions in pixels, and swap buffers. |

The launcher reports an incompatible window plugin before creating windows. Device creation reports a failure if the context cannot be activated or loaded, or if it fails the version or profile check. RHI continues through `GLFW_NO_API` and the existing native surface handoff. The plugin factories and existing plugin virtual tables were preserved.

## GLAD and ownership

The renderer calls standard OpenGL functions such as `glClear` and `glDrawArrays`. Its private `OpenGL.h` is the only file that includes the generated GLAD header. `GLPlugin` activates and validates each window context before it constructs a screen device. The loader uses `gladLoadGLUserPtr()` and resolves functions through `IOpenGLContext::GetProcAddress()`. [OpenGL.h](../../Source/RenderPlugin_GL/OpenGL.h) · [Loader implementation](../../Source/RenderPlugin_GL/OpenGL.cpp)

| Object | Owner and lifetime |
| --- | --- |
| Native OpenGL context | The GLFW window owns it. |
| Scenes | Each screen device owns its `Scene2D` and `Scene3D` by value. |
| Programs and VAOs | Each pipeline owns one program and one VAO for its device's context. |

Each window's context has independent GL objects. GLFW requests the version specified by `OpenGLContextRequirements`. The renderer checks that GLAD loaded successfully and the context has a core profile. It loads entry points for every new context and reloads them when switching windows on the launcher thread. Consecutive frames on the same context reuse the loaded functions. Failed activation or device teardown clears the cached context identity.

### Conan options

These options control the GLAD source Conan generates. At runtime, the loader initializes the generated entry points from the current context.

| Option | Reason |
| --- | --- |
| `shared=False` | Links GLAD statically into the renderer. The pinned recipe already defaults to this. |
| `gl_profile=core` | Generates the core-profile API. |
| `gl_version=3.3` | Matches the renderer baseline. The pinned recipe already defaults to 3.3. |
| `multicontext=False` | Generates global entry points for standard `gl*` calls. |
| `no_loader=True` | Omits GLAD's built-in platform loader because GLFW resolves the functions. |
| `extensions=GL_KHR_debug` | Limits extension generation to the debug extension. An empty extension list in the recipe includes all extensions. |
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
| `Scene3D` | Prepares view and projection matrices once per frame, then draws cubes in submission order. It owns a default `CubePipeline` and creates an additional cube pipeline for each material used. |

The scene objects persist across frames. The framework scene handles record into those objects for the current frame. The scenes, submissions, and concrete pipelines have separate files grouped under Render2D and Render3D. The 3D scene remaps zero-to-one projection depth to the OpenGL 3.3 clip range before passing matrices to its pipelines.

Each pipeline owns its VAO and its drawing state. The current primitives generate their geometry in their vertex shaders.

## Shaders and materials

The renderer owns its desktop GLSL background, rectangle, cube, and fallback shaders under [Assets/Shaders](../../Source/RenderPlugin_GL/Assets/Shaders). The install stages them in `Bin/RenderPluginGLData/Shaders`. The OpenGL driver compiles these sources.

Game materials keep their existing UUIDs and one-line `.mat` format. The GL backend resolves a material reference such as `Shaders/Cube2.frag` to `Shaders/Cube2.gl.frag` through the framework file manager. `Hello3D` ships dedicated OpenGL fragment shaders in the data directory beside its game plugin. A missing GL variant or first compilation failure logs a diagnostic and uses the GL fallback program.

Each concrete pipeline directly owns its VAO and [Program](../../Source/RenderPlugin_GL/Program.hpp). `Program::AttachShader()` infers a stage from the file extension, queues the source, and returns the builder for chaining. `Program::Link()` compiles those stages and links them, and consumes the queued source text on success or failure. Temporary GL shader objects are released after linking. Concrete pipelines choose the shaders and bind their own uniforms.

Each pipeline initializes and links its shaders during construction. Built-in pipelines are created per screen device, and a material pipeline is created on first use in that device's 3D scene. OpenGL keeps these programs for the device's lifetime and ignores render-cache invalidation signals. Restart the launcher to pick up GLSL edits.

## Build and verification

Follow the repository's [build instructions](../../README.md) to install Conan dependencies, configure, build, and stage the targets. Rerun Conan before configuring if the build uses the previous GLAD configuration. Run the installed examples from `Bin`.

```powershell
.\Launcher.exe .\Examples\SimpleGame .\GlfwWindowPlugin .\RenderPlugin_GL
.\Launcher.exe .\Examples\Hello3D .\GlfwWindowPlugin .\RenderPlugin_GL
```

Use `SimpleGame` to check two-window rendering, resize, minimize, restore, and shutdown. Use `Hello3D` to check material rendering and the fallback program. When testing shader edits, restart the example after each change.

By default, `RenderPlugin_GL_Tests` covers shader compilation and linking failures, temporary object cleanup, and pipeline resource ownership with [stubbed GL calls](../../Source/RenderPlugin_GL/Tests/Test_Programs.cpp).

On a graphics desktop, run `RenderPlugin_GL_Tests "[.windows-gl]"` with the matching GameFramework library on the runtime search path. This optional [context test](../../Source/RenderPlugin_GL/Tests/Test_Contexts.cpp) opens real GLFW windows to check entry-point reuse, switching, failure recovery, independent GL state, and window recreation. It passed in Windows Debug and Release. Debug framebuffer readback also verified distinct rendering with different pixel formats, resize and restore, and the custom material in `Hello3D`.
