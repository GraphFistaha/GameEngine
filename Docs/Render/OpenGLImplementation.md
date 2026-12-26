# OpenGL module implementation

`RenderPlugin_GL` implements the shared screen device and scene interfaces. Each output has a screen device that records game submissions on the CPU and uses its window's OpenGL context to draw and present them. [Rendering architecture and frame lifecycle](Overview.md) · [OpenGL plugin factory](../../Source/RenderPlugin_GL/dllmain.cpp)

## Window and context

At startup the launcher gets the context requirements from the renderer, passes them to the window factory, and then passes the resulting `IWindow&` to the renderer to create its screen device. Each output gets its own window, context, and screen device. [Launcher](../../Source/Launcher/main.cpp)

| Entity | Responsibility |
| --- | --- |
| `GLPlugin` | Requests OpenGL 3.3 core and a 24-bit depth buffer through `IOpenGLContextRequirements`. It passes the window and its context to the `ScreenDevice` constructor. [OpenGL plugin](../../Source/RenderPlugin_GL/dllmain.cpp) |
| `OpenGL` | Loads functions once during device construction. Activating a window selects its existing functions for all subsequent GL calls on the launcher thread. [Context initialization](../../Source/RenderPlugin_GL/OpenGL.cpp) |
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

OpenGL implements the [pipeline concept](Overview.md#pipelines) with C++ objects owned by the scenes. Each object owns a `Program`, a vertex array object (VAO), and the uniform locations used by its draw code. The scene passes in the current frame's data. The pipeline binds its program and VAO, sets depth testing, uploads uniforms, and calls `glDrawArrays()`. The current vertex shaders generate geometry from `gl_VertexID`. [Program](../../Source/RenderPlugin_GL/Program.hpp) · [Built-in shaders](../../Source/RenderPlugin_GL/Assets/Shaders)

| Pipeline | When the scene uses it | How it draws |
| --- | --- | --- |
| `BackgroundPipeline` | `Scene2D` runs it first if the game submitted a background color. | Uploads the RGB color to `uColor` and draws one full-screen triangle with depth testing disabled. [Background implementation](../../Source/RenderPlugin_GL/Render2D/BackgroundPipeline.cpp) |
| `Rect2DPipeline` | `Scene2D` passes the frame's rectangles after the background. | Uploads each rectangle's position and size to `uRect` and draws two triangles per rectangle in submission order with depth testing disabled. [Rectangle implementation](../../Source/RenderPlugin_GL/Render2D/Rect2DPipeline.cpp) |
| `CubePipeline` | `Scene3D` sorts opaque draw commands by pipeline. | Binds once per group, uploads `uView` and `uProjection` once, then uploads `uModel` and draws twelve triangles per cube with depth testing enabled. The scene remaps zero-to-one clip depth when required by the camera. [Cube implementation](../../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp) · [3D scene draw](../../Source/RenderPlugin_GL/Render3D/Scene3D.cpp) |

`Program` owns the linked OpenGL shader program. Its internal `ShaderSource` records the source path, stage, and loaded text while linking is pending. The `TemporaryObject` helper manages temporary shader and program handles during compilation and linking. [Program declaration](../../Source/RenderPlugin_GL/Program.hpp) · [Program implementation](../../Source/RenderPlugin_GL/Program.cpp)

Each device retains cube pipelines by resolved fragment shader path. A failed link is remembered to prevent repeated attempts. If the custom material fails to load or link, the same scene keeps using its default cube pipeline. Shader changes take effect after restart. [Scene3D.cpp](../../Source/RenderPlugin_GL/Render3D/Scene3D.cpp) · [CubePipeline.cpp](../../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp)

## Follow a cube from Hello3D

1. The game calls `SetCamera()` and submits seven cubes with `AddCube()`. The second cube carries a transform and the UUID for `Materials/Cube2.mat`. The `Cube` resolves that reference through its `AssetSlot`. [Hello3D source](../../Examples/Hello3D/dllmain.cpp) · [Cube type](../../Source/GameFramework/Render/Primitive3d/Cube.hpp) · [Asset guide](../Assets.md)
2. During submission, `Scene3D` requests the material from the shared cache and looks up a pipeline by the resolved fragment shader path. The material names `Shaders/Cube2.frag`. The pipeline loads `Shaders/Cube2.gl.frag` and links it with the built-in `Cube.vert`. A cube without a material, or whose material pipeline has no linked program, uses the default `CubePipeline` with `Fallback.frag`. [Scene selection](../../Source/RenderPlugin_GL/Render3D/Scene3D.cpp) · [Cube2.mat](../../Examples/Hello3D/Data/Materials/Cube2.mat) · [Cube pipeline](../../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp)
3. After sorting, the scene binds each active pipeline once, including its VAO and program. The pipeline enables depth testing, uploads camera matrices for the group and supplies a model matrix for each cube before it issues `glDrawArrays(GL_TRIANGLES, 0, 36)`. The built-in vertex shader defines the cube's triangles and transforms them. The selected fragment shader supplies the surface color. Once both scenes have drawn, the screen device swaps the window's buffers. [Cube draw](../../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp) · [Cube vertex shader](../../Source/RenderPlugin_GL/Assets/Shaders/Cube.vert) · [Cube2 fragment shader](../../Examples/Hello3D/Data/Shaders/Cube2.gl.frag) · [Screen device](../../Source/RenderPlugin_GL/ScreenDevice.cpp)

See [OpenGL rendering](OpenGL.md) for GLAD configuration and example launch commands.
