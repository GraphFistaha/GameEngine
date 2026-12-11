# Texture palettes

The [Assets module](../../Source/Assets/CMakeLists.txt) owns decoded texture data. [TextureAsset](../../Source/Assets/TextureAsset.hpp) reads virtual files and decodes them as tightly packed RGBA8 rows in top-to-bottom order. [TextureAssetCache](../../Source/Assets/TextureAssetCache.hpp) uses one entry per registered UUID and retains decoded pixels for the life of the cache. The caller reads encoded bytes on the file-system thread. Async requests decode those bytes on a worker and share the same result with later callers. A synchronous load waits for an existing decode. Failed reads and decodes stay empty for the life of the cache. The GL plugin installs the CPU cache while its devices are live. GPU uploads run on the launcher thread with the target context current.

The shared [TexturePalette](../../Source/GameFramework/Render/Internal/TexturePalette.hpp) takes a pixel view for upload and uses a [RenderPipeline](../../Source/GameFramework/Render/Internal/RenderPipeline.hpp) for binding. The material pipeline resolves the virtual path to a registered asset and gets decoded pixels from the cache. It uploads those pixels under the asset UUID. IDs belong to one context's palette and stay valid for its lifetime. Uploading the same key returns the existing ID. An empty result represents failure. Layer zero is valid.

## OpenGL

Each GL 3D scene selects and owns its palette. Both palettes use the texture allocator for empty storage and sampler parameters, and own their GL names and pixel uploads. The cube pipeline supplies its linked GL program for texture binding. Context teardown releases the palette with the context current. If the context cannot be activated, the device skips GL calls and the window destroys the context.

- **Bindless** is selected when the extension and the required entry points are available. It accepts dimensions up to the device's `GL_MAX_TEXTURE_SIZE` in each direction and returns the native resident 64-bit handle. A pipeline declares `layout(bindless_sampler) uniform sampler2D` with `GL_ARB_bindless_texture` enabled. The palette assigns the handle to that uniform. Teardown waits for outstanding draws before releasing residency.
- **Array** uses eight square buckets with sides of 32, 64, 128, 256, 512, 1024, 2048, and 4096 pixels, subject to device limits. A pipeline declares an eight-element `sampler2DArray` uniform and supplies one `uint` texture ID per draw. The low three bits select the bucket and the remaining bits select the layer. The shader uses constant-index sampler references in a switch to work on GLSL 3.3. The binding reserves eight consecutive fragment texture units.
- **Array growth** starts with one layer and doubles capacity up to the device's layer limit. The palette uses framebuffer blits to copy published layers into a replacement texture, uploads the new layer, and then replaces the bucket's texture name. Subsequent binds use the new name. The old array remains usable if allocation or copying fails. Both allocations occupy GPU memory during growth.

Both backends use one mip level. Materials default to linear filtering and clamp-to-edge wrapping. Sampler objects are cached by settings. The array palette binds a sampler on its eight texture units for each textured draw. The bindless palette retains a resident texture-and-sampler handle for each non-default setting used with an image, and uses the original texture handle for default sampling. It releases all handles before deleting textures and samplers. Uploads and subsequent draws in the same context are ordered by OpenGL. Array copies restore framebuffer bindings and the scissor enable state. Uploads restore texture binding and unpack state.

## Material files

Materials are UTF-8 JSON files with the `.mat.json` suffix. The OpenGL renderer uses the shared Assets module?s material cache. The cache reads JSON synchronously on the virtual file-system thread and shares parsed materials by UUID across outputs. Pipeline invalidation reads the current file again. Convert each older material by putting its shader path in `fragmentShader` and its optional texture path in `texture.path`. Update asset paths in the manifest and preserve their UUIDs.

```json
{
  "fragmentShader": "Shaders/Cube1.frag",
  "texture": {
    "path": "Textures/CubePattern.png",
    "wrapS": "repeat",
    "wrapT": "clampToEdge",
    "minFilter": "nearest",
    "magFilter": "linear"
  }
}
```

Omit `texture` for untextured materials. When the object is present, its virtual file `path` is required. Each wrap axis accepts `clampToEdge`, `repeat`, or `mirroredRepeat`. Each filter accepts `linear` or `nearest`. The loader logs invalid materials with their virtual path. GL links a new program before replacing the current material, so a failed reload leaves the last working program and texture settings in use. Textured GL materials resolve to `.array.gl.frag` and `.bindless.gl.frag` variants. The migrated Hello3D materials require the OpenGL renderer.

## Hello3D

Build and install the Debug configuration, then launch from its installed `Bin` directory. To force the array path on Windows, set the environment variable before launching.

```powershell
$env:GAMEENGINE_GL_TEXTURE_PALETTE = 'array'
.\Launcher.exe .\Examples\Hello3D .\GlfwWindowPlugin .\RenderPlugin_GL
```

Clear the variable to use automatic selection. The new cube should show the asymmetric colored texture while the original magenta and blue cubes remain visible. A palette growth check can upload two distinct images of the same size, compare the first shader ID before and after the second upload, and read or draw both layers to verify their pixels.

## JSON material validation

The Windows Debug OpenGL targets built and staged, and Hello3D reached its render loop and closed cleanly in forced array and automatic modes. Pixel readback passed on both array and bindless palettes. The check sampled one uploaded image with different wrap and filter settings, verified that its upload ID stayed stable, and exercised sampler-only reload and preservation of the previous material after invalid JSON. The shared loader accepted shader-only materials and default sampler settings, and rejected malformed JSON, legacy material text, and invalid fields. The framework suite passed 19 assertions in 8 cases.

## Earlier texture palette validation

The installed Windows Debug build rendered all four texture swatches and both original cubes in Hello3D with forced array and automatic bindless selection on an AMD Radeon 610M. The driver check verified mip dimensions, layer count, and wrapping on an empty allocation. It read back two distinct layers after array growth, checked UUID lookup and duplicate uploads, and uploaded and bound a resident 3×5 bindless texture. The framework suite passed 19 assertions in 8 cases. GL SimpleGame passed resize and minimize/restore. RHI SimpleGame launched and exited. The additional RHI Hello3D run reported the render-pass and subpass errors documented in the [OpenGL integration notes](OpenGL.md), and its window capture failed.
