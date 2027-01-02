# OpenGL module implementation

`RenderPlugin_GL` implements the shared screen device and scene interfaces. Each output has a screen device that records game submissions on the CPU and uses its window's OpenGL context to draw and present them. [Rendering architecture and frame lifecycle](Overview.md) · [OpenGL plugin factory](../../Source/RenderPlugin_GL/dllmain.cpp)

## Window and context

At startup the launcher gets the context requirements from the renderer, passes them to the window factory, and then passes the resulting `IWindow&` to the renderer to create its screen device. Each output gets its own window, context, and screen device. [Launcher](../../Source/Launcher/main.cpp)

| Entity | Responsibility |
| --- | --- |
| `GLPlugin` | Requests OpenGL 4.3 core and a 24-bit depth buffer through `IOpenGLContextRequirements`. It checks indirect drawing support and transfers the loaded function table to the screen device. [OpenGL plugin](../../Source/RenderPlugin_GL/dllmain.cpp) |
| `OpenGL` | Loads functions once before device construction. Activating a window selects its existing functions for all subsequent GL calls on the launcher thread. [Context initialization](../../Source/RenderPlugin_GL/OpenGL.cpp) |
| `GlfwPlugin` | Implements `IOpenGLWindowFactory` and creates a `GlfwWindow` using the requested context settings. [GLFW plugin](../../Source/GlfwWindowPlugin/dllmain.cpp) |
| `GlfwWindow` | Owns the native window and its OpenGL context. It implements `IOpenGLContext` so the renderer can make the context current, resolve entry points, read framebuffer dimensions in pixels, and swap buffers. [Window implementation](../../Source/GlfwWindowPlugin/GlfwWindow.cpp) |

## Render objects

| Entity | Responsibility and lifetime |
| --- | --- |
| `RenderPluginGL::ScreenDevice` | The launcher owns it. It borrows the window and its context interface, manages the active frame, and owns both scenes. It draws into the window context's default framebuffer and presents through `SwapBuffers()`. [Screen device](../../Source/RenderPlugin_GL/ScreenDevice.cpp) |
| `Scene2D` | Persists with the screen device. It records the frame's background and rectangles and owns a `BackgroundPipeline` and a `Rect2DPipeline`. [2D scene](../../Source/RenderPlugin_GL/Render2D/Scene2D.hpp) |
| `Scene3D` | Persists with the screen device. It records the frame's camera and cubes, prepares view and projection matrices, and owns the default and shader-specific `CubePipeline` objects. [3D scene](../../Source/RenderPlugin_GL/Render3D/Scene3D.hpp) |
| `Scene2D::Submission` and `Scene3D::Submission` | Implement the game-facing scene interfaces. Each handle is owned by the caller and borrows its scene for the current frame. [2D submission](../../Source/RenderPlugin_GL/Render2D/Scene2DSubmission.hpp) · [3D submission](../../Source/RenderPlugin_GL/Render3D/Scene3DSubmission.hpp) |
| Pipeline objects | Own the resources and apply the OpenGL state for a draw path. See [Pipeline objects](#pipeline-objects) for the concrete classes and their inputs. |

The launcher renders one output at a time on its main thread. Each device activates its own context during `BeginFrame()` and again before destroying its pipelines. If activation fails during teardown, the device tells the pipelines to discard their handles. Resources are reclaimed when the window and context are destroyed. [ScreenDevice.hpp](../../Source/RenderPlugin_GL/ScreenDevice.hpp) · [ScreenDevice.cpp](../../Source/RenderPlugin_GL/ScreenDevice.cpp)

## How a game scene becomes a draw

1. **Reset frame data.** `ScreenDevice::BeginFrame()` activates the window's context and resets both scenes. The background, rectangle list, camera, and cube list are fresh for each successful frame. Pipeline instances persist. [ScreenDevice.cpp](../../Source/RenderPlugin_GL/ScreenDevice.cpp) · [Scene2D.cpp](../../Source/RenderPlugin_GL/Render2D/Scene2D.cpp) · [Scene3D.cpp](../../Source/RenderPlugin_GL/Render3D/Scene3D.cpp)
2. **Record in the game callback.** `AcquireScene2D()` and `AcquireScene3D()` create submission handles during an active frame. `AddRect()` and `SetCamera()` copy their values. `AddCube()` resolves the pipeline on the active context and records a transform. `SetBackground()` saves the color in the handle and publishes it when the handle is destroyed. Keep handles local to `Render()` so that destruction happens before drawing starts. [2D submission](../../Source/RenderPlugin_GL/Render2D/Scene2DSubmission.cpp) · [3D submission](../../Source/RenderPlugin_GL/Render3D/Scene3DSubmission.cpp)
3. **Execute and present.** `EndFrame()` closes scene acquisition, clears the default framebuffer's color buffer to black, and clears depth. It asks the 2D scene to draw, then the 3D scene, and finally swaps buffers through the context interface. [ScreenDevice.cpp](../../Source/RenderPlugin_GL/ScreenDevice.cpp)

## Pipeline objects

The scene owns its [pipelines](Overview.md#pipelines). Each pipeline owns a linked [Program](../../Source/RenderPlugin_GL/Shaders/Program.h), selects rendering state and uploads uniforms. The 2D pipelines also bind their own VAOs. The 3D scene binds shared geometry and object data.

| Pipeline | When the scene uses it | How it draws |
| --- | --- | --- |
| `BackgroundPipeline` | `Scene2D` runs it first if the game submitted a background color. | Uploads the RGB color to `uColor` and draws one full-screen triangle with depth testing disabled. [Background implementation](../../Source/RenderPlugin_GL/Render2D/BackgroundPipeline.cpp) |
| `Rect2DPipeline` | `Scene2D` passes the frame's rectangles after the background. | Uploads each rectangle's position and size to `uRect` and draws two triangles per rectangle in submission order with depth testing disabled. [Rectangle implementation](../../Source/RenderPlugin_GL/Render2D/Rect2DPipeline.cpp) |
| `CubePipeline` | The scene binds once for all nonempty groups using the program. | [CubePipeline](../../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp) binds its program, enables depth testing and sets the view and projection matrices. The scene handles the draw and camera depth conversion. |

`Program` owns the linked OpenGL shader program. At attachment time, [PreprocessShader](../../Source/RenderPlugin_GL/Shaders/ShaderPreprocessor.cpp) consumes the optional `std::initializer_list<std::string_view>` and assembles one owned string. Each queued `ShaderSource` retains this string, the diagnostic path and the inferred stage. The private GLSL reader releases the original text after preprocessing. Each attachment reads its own includes through the file manager.

Expansion registers the normalized root and each include before descending, which breaks cycles. Generated `#line` directives use source number zero for the root and assign subsequent numbers in first-encounter order. Preprocessing logs failures and returns an empty string. The next link rejects the queue before allocating GL objects if any attachment failed.

At link time the program converts `RenderPluginGL::ShaderStage` to a GL constant and passes the assembled text and explicit length to `glShaderSource`. The queued strings are released on success or failure. The `TemporaryObject` helper manages temporary shader and program handles during compilation and linking. [Program declaration](../../Source/RenderPlugin_GL/Shaders/Program.h) · [Program implementation](../../Source/RenderPlugin_GL/Shaders/Program.cpp)

Each device retains cube pipelines by resolved fragment shader path. A failed link is remembered to prevent repeated attempts. If the custom material fails to load or link, the same scene keeps using its default cube pipeline. Shader changes take effect after restart. [Scene3D.cpp](../../Source/RenderPlugin_GL/Render3D/Scene3D.cpp) · [CubePipeline.cpp](../../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp)

## Follow a cube from Hello3D

1. The game calls `SetCamera()` and submits eight cubes with `AddCube()`. The second cube carries a transform and the UUID for `Materials/Cube2.mat`. The `Cube` stores the resolved material metadata in its `AssetSlot`. Submission uses a local copy from `GetMaterial()` and selects the default pipeline for an empty asset. [Hello3D source](../../Examples/Hello3D/dllmain.cpp) · [Cube type](../../Source/GameFramework/Render/Primitive3d/Cube.hpp) · [Asset guide](../Assets.md)
2. During submission, `Scene3D` requests the material from the shared cache and looks up a pipeline by the resolved fragment shader path. The material names `Shaders/Cube2.frag`. `Scene3D` resolves `Shaders/Cube2.gl.frag` while keeping the shader UUID. `CubePipeline::Create(const Asset &)` pairs this fragment asset with the built-in `Cube.vert` asset returned by value from `CubeGeometryCache::GetVertexShader()`. A cube without a material, or whose material pipeline has no linked program, uses the default `CubePipeline` with `Fallback.frag`. [Scene selection](../../Source/RenderPlugin_GL/Render3D/Scene3D.cpp) · [Cube2.mat](../../Examples/Hello3D/Data/Materials/Cube2.mat) · [Cube pipeline](../../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp)
3. The scene binds the shared mesh, selects the active material program and draws the group. The [cube vertex shader](../../Source/RenderPlugin_GL/Assets/Shaders/Cube.vert) transforms each instance. [Cube2.gl.frag](../../Examples/Hello3D/Data/Shaders/Cube2.gl.frag) supplies its color. The device swaps buffers after both scenes finish.

See [OpenGL rendering](OpenGL.md) for GLAD configuration and example launch commands.

## Opaque cube batching

1. Each linked pipeline reserves an untextured `MaterialGroup` and assigns another stable group to each distinct [pair of texture handles](Textures.md). Materials resolving to the same fragment path share a pipeline. Missing or failed materials use the default group when available.
2. [CubeGeometryCache](../../Source/RenderPlugin_GL/Render3D/CubeGeometryCache/CubeGeometryCache.cpp) retains 24 face-local positions with UVs, 36 indices and one VAO per device. Its sparse map stores submitted matrices in order within each group. Clearing a frame preserves capacity.
3. [Scene3D](../../Source/RenderPlugin_GL/Render3D/Scene3D.cpp) visits the default group then cached custom pipelines. [DrawCallBuffer](../../Source/RenderPlugin_GL/DrawCallBuffer.cpp) copies nonempty groups into contiguous staging storage. Each command records its first object record as `baseInstance` and its group size as `instanceCount`.
4. The scene uploads the instance records and commands once each, growing buffers with `glBufferData` and reusing storage with `glBufferSubData`. The vertex shader indexes the `std430` array of 80-byte instances at binding zero using `gl_BaseInstanceARB + gl_InstanceID`.
5. The scene calls `glMultiDrawElementsIndirect` once per active pipeline with one 20-byte command for each nonempty material group. The CPU knows the count. No compute pass or count buffer is required.

Oversized groups are rejected with a diagnostic. Failed buffer growth skips the 3D draw. If the mesh allocation fails, the cache releases partial resources and accepts no instances. Context loss discards GPU handles without calling an unavailable driver.
