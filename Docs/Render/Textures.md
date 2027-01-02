# Material textures

The OpenGL renderer supports two optional slots on [cube materials](../Materials.md). A slot name selects its shader field, so changing the order of the JSON entries has no effect on rendering.

## Author a material

Register the JSON as `Material`, its logical fragment path as `ShaderSource` and each image as `Picture` in the game database. See the [Hello3D manifest](../../Examples/Hello3D/Data/.assetList) and [tile shader](../../Examples/Hello3D/Data/Shaders/Tiles.gl.frag).

```json
{
  "fragmentShader": "Shaders/Tiles.frag",
  "textures": [
    {
      "slot": "diffuse",
      "path": "Textures/Glaze.tga",
      "sampler": {
        "minFilter": "linear",
        "magFilter": "linear",
        "wrapU": "repeat",
        "wrapV": "repeat"
      }
    },
    { "slot": "normal", "path": "Textures/Relief.tga" }
  ]
}
```

Omit `sampler` or individual fields to use the defaults shown above. Both filters accept `nearest` and `linear`. Each wrap axis accepts `repeat`, `mirroredRepeat` or `clampToEdge`. Duplicate slots, unknown slot names, invalid sampler settings and unresolved pictures invalidate the material.

## Sample the textures

Place the include immediately after the root version directive. It declares the flat material input and requires the bindless extension when the renderer supplies `BINDLESS_TEXTURES`.

```glsl
#version 430 core
#include <Shaders/Textures/MaterialTexture.frag>

in vec2 uv;
out vec4 fragColor;

void main()
{
    fragColor = material_diffuse(uv);
}
```

| Slot | Raw handle | Helper | Default for an omitted slot |
| --- | --- | --- | --- |
| `diffuse` | `material.diffuseTexture` | `material_diffuse(uv)` | White |
| `normal` | `material.normalTexture` | `material_normal(uv)` | Positive tangent-space Z |

Use `material_texture(handle, uv)` for the raw RGBA sample. Its zero-handle result is white. The normal helper handles an absent map separately and remaps RGB to [-1, 1]. Hello3D visualizes normals without applying lighting. Textures use a single RGBA8 level with no automatic sRGB conversion.

## Loading and lifetime

1. The framework preloads material metadata. At first submission, each device's [TextureCache](../../Source/RenderPlugin_GL/Textures/TextureCache.cpp) resolves a picture UUID and sampler description. Slots with the same pair reuse a texture.
2. [Image](../../Source/GameFramework/Render/Textures/Image.cpp) decodes through stb_image callbacks on the framework binary reader. Pixel rows start at the top. The renderer expands grayscale channels and accepts RGB or RGBA directly.
3. [Texture](../../Source/RenderPlugin_GL/Textures/Texture.cpp) allocates immutable GL storage and configures a sampler before obtaining a resident handle in `Create`. The palette owns this move-only object. `Upload` changes the pixels without changing residency. The cache publishes the handle only after a successful transfer.
4. The cache remembers failures and keeps successful GPU allocations until device shutdown. Restart after changing assets. Normal teardown waits for submitted draws before retiring handles and deleting objects. Context loss abandons handles without driver calls.

## Drawing and verification

[MaterialData](../../Source/RenderPlugin_GL/Textures/MaterialData.hpp) stores each 64-bit handle as two unsigned words, low word first. The object SSBO at binding zero holds a 64-byte model matrix followed by diffuse and normal handles at offsets 64 and 72. Its stride is 80 bytes. The [vertex shader](../../Source/RenderPlugin_GL/Assets/Shaders/Cube.vert) forwards the material without interpolation and interpolates UVs separately.

ARB bindless sampling requires dynamically uniform sampler selection. The scene groups matching handles under each shader program, including nonconsecutive submissions. One multi-draw submits a command per group. No per-material texture-unit changes or separate handle buffer are needed.

Run the GL tests with `[Textures]` to check residency, uploads, resource cleanup, material grouping and pixel sampling. In the installed Hello3D sample, look for a split tile face to the left of the magenta cube. On devices without bindless support, that tile uses the magenta fallback too. Only the bindless implementation of `ITexturePalette` ships in this version.
