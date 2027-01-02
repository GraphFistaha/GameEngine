# Rendering architecture and frame lifecycle

A game describes what to draw for each output. The renderer turns those submissions into draws through its pipelines and presents the frame through a screen device.

## Devices and outputs

The launcher passes an `IWindow&` to `RenderPlugin::CreateScreenDevice()` and owns the returned screen device. On each successful frame, it passes the same object to the game as an `IDevice&`. The window plugin provides the native window and the operations the renderer needs to present. The screen device manages rendering to that window. [Launcher](../../Source/Launcher/main.cpp)

| Entity | Responsibility |
| --- | --- |
| `IWindow` | Identifies the window and provides window lifecycle and resize notifications. [Window interface](../../Source/GameFramework/PluginInterfaces/WindowsPlugin.hpp) |
| `RenderPlugin` | Creates screen devices and provides plugin-wide hooks for resource preloading and per-iteration work. [Renderer interfaces](../../Source/GameFramework/PluginInterfaces/RenderPlugin.hpp) |
| `IDevice` | The game's interface for drawing to one output. It exposes `AcquireScene2D()`, `AcquireScene3D()`, the output ID through `GetOwnerId()`, and the aspect ratio. [Renderer interfaces](../../Source/GameFramework/PluginInterfaces/RenderPlugin.hpp) |
| `IScreenDevice` | Extends `IDevice` with `BeginFrame()`, `EndFrame()`, `Refresh()`, `OnResize()`, and access to the window. The launcher owns it through `ScreenDeviceUPtr`. [Renderer interfaces](../../Source/GameFramework/PluginInterfaces/RenderPlugin.hpp) |
| `ScreenDevice` | The renderer's concrete implementation of `IScreenDevice`. OpenGL's implementation owns a 2D and a 3D scene and uses the window's context to draw and present. [OpenGL screen device](../../Source/RenderPlugin_GL/ScreenDevice.hpp) |

## Scenes and primitives

The game acquires a scene handle inside `GamePlugin::Render(IDevice&)`. The handle accepts typed data for the current frame. The renderer owns the underlying scene and its draw pipelines. [Game plugin interface](../../Source/GameFramework/PluginInterfaces/GamePlugin.hpp) · [OpenGL scene ownership](OpenGLImplementation.md#render-objects)

| Entity | Responsibility |
| --- | --- |
| `IRenderableScene2D` | Accepts a background color through `SetBackground()` and rectangles through `AddRect()`. The game owns the submission handle through `Scene2DUPtr`. [2D scene interface](../../Source/GameFramework/Render/Scene2d.hpp) |
| `IRenderableScene3D` | Accepts a camera through `SetCamera()` and cubes through `AddCube()`. The game owns the submission handle through `Scene3DUPtr`. [3D scene interface](../../Source/GameFramework/Render/Scene3d.hpp) |
| `IRenderPrimitive` | A base type with a virtual destructor. Scene methods accept concrete types and the renderer supplies the draw behavior. [Primitive base](../../Source/GameFramework/Render/RenderPrimitive.hpp) |
| `Rect2d` | Describes one drawable rectangle by its left and top position, width, and height. [Rectangle type](../../Source/GameFramework/Render/Primitive2d/Rect2d.hpp) |
| `Cube` | Describes one drawable cube by its transform and an optional material reference. [Cube type](../../Source/GameFramework/Render/Primitive3d/Cube.hpp) |
| `Camera` | Derives from `IRenderPrimitive` and supplies view and projection matrices for the 3D scene. `PerspectiveSettings` and `OrthogonalSettings` supply its projection parameters. [Camera and projection settings](../../Source/GameFramework/Render/Primitive3d/Camera.hpp) |
| Background | Scene state supplied as a `Color3f` RGB value. OpenGL draws it with its own pipeline when the game sets a color. [Color types](../../Source/GameFramework/Render/Color.hpp) · [OpenGL 2D scene](../../Source/RenderPlugin_GL/Render2D/Scene2D.cpp) |

A **rendering primitive** describes a shape the game can submit, such as a rectangle or cube. The pipeline turns that description into geometry for the graphics API. For example, OpenGL draws one submitted rectangle as two triangles. [OpenGL rectangle pipeline](../../Source/RenderPlugin_GL/Render2D/Rect2DPipeline.cpp)

## Pipelines

A **pipeline** is a reusable renderer object that implements a particular way of drawing. It brings together the shaders, how their inputs are supplied, draw state such as depth testing, and the draw commands. The concept is backend-independent. Each backend defines its own pipeline objects and implements them with its graphics API. The game's rendering interface ends at scene submission. [Renderer interfaces](../../Source/GameFramework/PluginInterfaces/RenderPlugin.hpp) · [OpenGL pipelines](OpenGLImplementation.md#pipeline-objects)

The game chooses the primitive, its placement, the camera, and any material reference supported by the primitive. The renderer's scene chooses the pipeline and draw order. A material can influence the pipeline selection and supply part of its shading. In `Hello3D`, each [JSON material](../Materials.md) names a fragment shader. OpenGL groups opaque cubes by material during submission. One shared indexed mesh and a scene-wide buffer of transforms and [texture handles](Textures.md) let the scene issue one multi-draw per active cube pipeline. [Hello3D walkthrough](OpenGLImplementation.md#follow-a-cube-from-hello3d)

## What happens in one frame

```mermaid
sequenceDiagram
    participant L as Launcher
    participant D as Screen device
    participant G as Game plugin
    participant S as Renderer scene
    participant P as Pipeline
    participant W as Engine window
    L->>D: BeginFrame()
    D-->>L: Frame available?
    alt Frame is ready
        L->>G: Render(IDevice&)
        G->>D: Acquire a scene
        G->>S: Record through the submission handle
        G-->>L: Return
        L->>D: EndFrame()
        D->>S: Draw recorded scene
        S->>P: Draw with selected pipeline
        D->>W: Present the frame
    end
```

- **Prepare the output.** A device returns `false` from `BeginFrame()` when it cannot produce a frame. The launcher then moves to the next output. OpenGL uses the framebuffer size in pixels to set the aspect ratio and viewport and skips a frame when the window has no drawable area or its context cannot be made current. [Launcher](../../Source/Launcher/main.cpp) · [OpenGL screen device](../../Source/RenderPlugin_GL/ScreenDevice.cpp)
- **Describe the scene.** Keep scene handles inside `Render()` so their submissions are ready when drawing starts. A game can use the output ID to choose content and the device aspect ratio to set its projection. [OpenGL submission lifecycle](OpenGLImplementation.md#how-a-game-scene-becomes-a-draw)
- **Finish the output.** OpenGL clears the window's default framebuffer, draws the 2D scene followed by the 3D scene, and swaps the window's buffers before the launcher advances to the next device. [OpenGL frame execution](../../Source/RenderPlugin_GL/ScreenDevice.cpp)

## Resizing, multiple outputs, and teardown

The launcher forwards each engine window's resize notification to its screen device. OpenGL reads the current framebuffer size at each frame start, so it picks up changes when the next drawable frame begins. Each output gets its own device and its own render callback on the launcher thread. In `SimpleGame`, the two calls submit different rectangles and backgrounds based on the output ID. [Launcher](../../Source/Launcher/main.cpp) · [OpenGL screen device](../../Source/RenderPlugin_GL/ScreenDevice.cpp) · [SimpleGame source](../../Examples/SimpleGame/dllmain.cpp)

The screen device borrows the window, so the launcher destroys the device first. This gives the renderer access to the window during graphics resource cleanup. [Launcher](../../Source/Launcher/main.cpp) · [Plugin loading and main loop](../RuntimeLifecycle.md)
