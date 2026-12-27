# Give a cube a material

A material selects a fragment shader for an opaque cube. The OpenGL renderer supplies the cube geometry and vertex shader. This version supports constant colors. Texture bindings and per-material parameters are deferred.

## Author the files

Use the [Hello3D data directory](../Examples/Hello3D/Data) as a working example. Each manifest entry needs its own UUID. The paths are relative to the mounted database root.

```text
uuid;type;path
e4c881a0-da55-4c8a-a730-d24e223809af;ShaderSource;Shaders/Cube1.frag
F04FEDBD-BCB1-4407-840D-AAF518B8ACE2;Material;Materials/Cube1.mat
```

Save the following UTF-8 JSON in `Materials/Cube1.mat`. The string must identify a registered `ShaderSource`.

```json
{
  "fragmentShader": "Shaders/Cube1.frag"
}
```

OpenGL replaces the last extension with `.gl.frag`. Ship the OpenGL source in `Shaders/Cube1.gl.frag` beside the logical shader. The manifest keeps the logical path. For example, this shader produces a solid red surface.

```glsl
#version 330 core
out vec4 fragColor;
void main()
{
    fragColor = vec4(1, 0, 0, 1);
}
```

## Attach the material

Load the database once in the game constructor. Here `gameDirectory` is the directory containing the game library. Keep the UUID in a game member and submit the cube inside the frame's scene handle.

```cpp
GameFramework::Uuid red;

// During game construction
auto & registry = GameFramework::GetAssetsRegistry();
registry.LoadDatabase(gameDirectory / "Hello3D_Data");
const GameFramework::Asset asset = registry.GetAsset("Materials/Cube1.mat");
if (asset && asset.GetType() == GameFramework::AssetType::Material)
{
  red = asset.GetUUID();
}

// Inside Render after acquiring the scene and setting the camera
scene->AddCube(GameFramework::Render::Cube({-3, 2, 0}, red));
```

The [Hello3D example](../Examples/Hello3D/dllmain.cpp) submits alternating red and blue cubes with an unassigned magenta cube in the middle.

## Loading and drawing

The launcher owns a single [cache registration](../Source/Assets/CacheRegistration.cpp) around the plugin lifetimes. Its constructor registers the caches and its destructor removes them. Keep this scope unique. The launcher preloads all registered materials synchronously before the renderer preload hook.

[`Material::ReadText(path)`](../Source/Assets/Materials/Material.cpp) opens the virtual file, parses the JSON and validates the shader reference. A successful material retains the validated logical shader asset. `Material::GetFragmentShader()` returns an independent `GameFramework::Asset` value. Use `.GetPath()` on that value to access the logical path. Invalid documents and references return null. `Material::WriteText(stream, material)` writes the logical shader path back to JSON. Direct reads bypass caching.

Use the [material cache](../Source/Assets/Materials/MaterialCache.cpp) on the launcher thread to share results by UUID. Pass the address of a valid local asset. Deferred reads copy the path before returning.

| Request | Behavior |
|---|---|
| `Load<Assets::Material>(&asset)` | On a miss, queue one read and return null. Repeated requests while pending also return null. |
| `Load<Assets::Material>(&asset, false)` | Read immediately if missing or pending. A previously queued task then skips the read. Preload and OpenGL submission use this path. |
| `Get<Assets::Material>(&asset)` | Return the loaded object or null without starting work. |

The launcher drains the framework task queue on its main thread before rendering. Deferred reads can still take frame time. Successful loads and failures remain cached until teardown. Destroying the cache before a task runs cancels that pending read.

Games using cube UUIDs need only GameFramework. Consumers of concrete material data link both `Assets` and `GameFramework` directly and include `<Assets.hpp>`. The JSON parser stays private to Assets.

On first use, `Scene3D` resolves the OpenGL variant and passes a shader asset with the original UUID and the resolved path to `CubePipeline::Create`. The [GLSL cache](Assets.md#glsl-source-assets) shares the source across windows. Each screen device links the selected fragment shader with its built-in cube vertex shader on first submission. Materials selecting the same shader share a pipeline on that device. The [scene](../Source/RenderPlugin_GL/Render3D/Scene3D.cpp) groups opaque cubes as they arrive. Each active pipeline binds once and uploads its camera matrices once. One indexed indirect draw renders all cubes in that group using model matrices from the [shared scene SSBO](Render/OpenGLImplementation.md#opaque-cube-batching).

An unassigned cube uses the magenta fallback. For unexpected magenta, check the manifest type, JSON path, deployed GL variant and shader diagnostics. Failed links are remembered per device. If fallback also fails, only affected cubes are skipped. Restart after editing materials or shaders.
