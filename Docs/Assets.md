# Assets and caches

Get an asset's metadata from the registry and request its loaded data from the cache. An `Asset` identifies the resource by UUID, type, and virtual path. A concrete `IAssetData` owns the resulting resource. The cache creates and loads these objects on behalf of callers. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)

## What each interface is for

| Interface or type | Responsibility |
| --- | --- |
| [`Asset`](../Source/GameFramework/Assets/Asset.hpp) | Holds a catalog entry with its UUID, `AssetType`, and virtual path. |
| [`AssetsRegistry`](../Source/GameFramework/Assets/AssetsRegistry.hpp) | Owns catalog entries loaded from `.assetList` and indexes them by UUID, virtual path, and type. |
| [`AssetSlot`](../Source/GameFramework/Assets/AssetSlot.hpp) | Owns an `Asset` of the expected type or an empty value. A cube uses a slot for its material. |
| [`IAssetData`](../Source/GameFramework/Assets/Asset.hpp) | Represents usable resource data. The legacy `IsReadyToUse()` query is deprecated. |
| [`IAssetCache`](../Source/GameFramework/Assets/AssetCache.hpp) | Lets callers request shared runtime data for an `Asset`. The concrete cache controls loading, reuse, and eviction. |
| [`AssetCacheRegistry`](../Source/GameFramework/Assets/AssetCache.hpp) | Owns registered caches and finds them by the C++ type of the data they cache. |

## Request and reuse loaded data

1. Look up the catalog entry with `GetAssetsRegistry().GetAsset(uuid)` or its path overload and handle a missing entry. Find the concrete cache with `GetAssetCacheRegistry().Get<CacheType>()`. [AssetsRegistry.hpp](../Source/GameFramework/Assets/AssetsRegistry.hpp) · [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)
2. Call `cache->Load<DataType>(&asset)` to request the loaded resource. A cache can look up the UUID and return a shared reference to a resource it already holds. On a miss, the cache decides when to invoke the reader. For example, `Material::ReadText()` opens the virtual file, validates its contents and constructs the material. [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp) · [Virtual file system](VirtualFileSystem.md)
3. Use the returned data when the pointer is non-null. The concrete cache defines what `Load()` returns on failure or while a read is pending, and how it handles the `async` argument. `Get<DataType>(&asset)` is the lookup for data already in the cache. Reuse avoids repeating file reads, decoding, or resource creation for each caller. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)

### Make room with LRU eviction

A concrete cache can track how recently each entry was used and maintain a budget for loaded data. If a new asset fits the budget on its own, check whether there is enough room before allocating its payload. Evict the least recently used entries that have no active consumers until the payload fits. For example, with a 64 MiB budget and 52 MiB resident, a 20 MiB asset needs at least 8 MiB reclaimed before loading.

Removing a cache entry releases the cache's `shared_ptr`. The payload stays alive while a caller holds another reference, so count only memory you can reclaim. If the payload exceeds the total budget, or active resources leave too little reclaimable memory, the cache reports that the load cannot fit. LRU is a policy a concrete cache can implement using the shared-data interface. [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)

## How long metadata and loaded data live

`LoadDatabase(path)` reads a directory's `.assetList`. Each row after the header records a UUID, type, and virtual path, separated by semicolons. The registry mounts the directory at `/` and owns its `Asset` objects until the database is deleted or the registry is destroyed. Path lookup returns the latest registered asset at that path. [AssetsRegistry.cpp](../Source/GameFramework/Assets/AssetsRegistry.cpp) · [Hello3D manifest](../Examples/Hello3D/Data/.assetList)

Both `GetAsset()` overloads return an independent copy. A miss returns `Asset{}` with type `Unknown`, a null UUID and an empty path. Check `if (asset)` before using its metadata. This checks for a known type and does not check file availability.

`AssetSlot` keeps a copy of the selected metadata. A missing or wrong-type selection leaves the slot unchanged. `ClearAsset()` resets it. Binary records store a single UUID, with a null UUID representing an empty slot. `AssetSlot::GetAsset()` and `Cube::GetMaterial()` return copies that survive clearing the slot or removing the database.

`GetAssetsByType()` still exposes borrowed entries. Release these references before changing the registry. Cache methods borrow the address of a local asset for the call. Deferred reads must copy any required path or UUID. A `shared_ptr<IAssetData>` keeps the resource alive through its last owner. `DeleteDatabase()` removes metadata from the UUID, path and type indices. The directory remains mounted and cached data stays resident. [AssetsRegistry.cpp](../Source/GameFramework/Assets/AssetsRegistry.cpp) · [AssetSlot.cpp](../Source/GameFramework/Assets/AssetSlot.cpp)

## Add a new asset type

1. **Choose a manifest category.** Use an existing `AssetType` when it describes the file. A new audio format, for example, can use `AssetType::Audio`. A new shared category requires updating the enum and the name-to-type and type-to-name conversions. Follow the project approval rules for changes to public framework APIs. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [Asset type conversions](../Source/GameFramework/Assets/Utils.cpp) · [Contributor guide](../AGENTS.md)
2. **Register and stage a file.** Add a stable UUID, the category name, and the path to the game's `.assetList`. Stage the manifest and the referenced file together, then load the directory with `LoadDatabase()`. [Hello3D manifest](../Examples/Hello3D/Data/.assetList) · [Hello3D install rules](../Examples/Hello3D/CMakeLists.txt)
3. **Publish complete data.** Parse and validate input before constructing a new asset object. Report a failed load through the cache result. Use `WriteText()` or `WriteBinary()` when the format supports saving. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [FileStream.hpp](../Source/GameFramework/Files/FileStream.hpp)
4. **Keep loading policy in the cache.** Add or extend a concrete `IAssetCache` with `LoadBase()` and `GetBase()`. Declare its `CachedAsset` alias as the concrete data type so the subsystem can register it with `ConstructCache<CacheType>()`. Delegate file reading and validation to the asset type. Document when callers can expect a result and how queued work behaves at teardown. [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp) · [AssetCache.cpp](../Source/GameFramework/Assets/AssetCache.cpp)

## OpenGL material example

[Hello3D](../Examples/Hello3D/dllmain.cpp) uses the UUIDs of two JSON materials. The launcher preloads them through the shared [material cache](../Source/Assets/Materials/MaterialCache.cpp). OpenGL groups opaque cubes by resolved shader program per device. See [Materials](Materials.md) for the authoring workflow.

## Installed paths

| Data | Installed location | Runtime lookup |
| --- | --- | --- |
| OpenGL built-in shaders | `Bin/RenderPluginGLData/Shaders` | Virtual paths relative to the root mounted from the launcher working directory. Start the installed launcher from `Bin`. |
| `Hello3D` database, materials, and shaders | `Bin/Examples/Hello3D_Data` | The game's factory passes the library directory to the game, which loads the neighboring `Hello3D_Data` directory. The standard Windows install places the plugin in `Bin/Examples`. |

The OpenGL plugin loads its [built-in shader manifest](../Source/RenderPlugin_GL/Assets/.assetList) before creating devices. Its virtual paths include the `RenderPluginGLData/` prefix and resolve from the launcher's working directory.

The install rules use `TARGET_ASSETS_DIRECTORY` to stage the source directories. Preserve these relative paths when adding assets or changing packaging. [Asset install helper](../Source/assets.cmake) · [OpenGL install rules](../Source/RenderPlugin_GL/CMakeLists.txt) · [Hello3D install rules](../Examples/Hello3D/CMakeLists.txt)

## GLSL source assets

[`GLSLShader`](../Source/Assets/Shaders/GLSLShader.hpp) owns immutable source text and its `ShaderStage`. The final extension selects vertex (`.vert`), fragment (`.frag`, including `.gl.frag`) or geometry (`.geom`). `ReadText(path)` reads through the file manager and strips a UTF-8 BOM. Unsupported extensions, missing files, short reads, empty text and embedded nulls fail the read. Keep the shader alive while using the `std::string_view` from `GetSource()`. Compilation happens on the rendering device.

The launcher's `Assets::CacheRegistration` registers [`GLSLShaderCache`](../Source/Assets/Shaders/GLSLShaderCache.cpp) alongside the material cache. Only materials are preloaded. On the launcher thread, pass a `ShaderSource` asset with a valid UUID and the resolved GLSL path to `Load<Assets::GLSLShader>(&asset, false)`. Both values of the async hint load synchronously. A successful read stays cached by UUID across windows. Use one resolved GLSL source per UUID. Failed reads can be retried and `Get` only looks up existing entries.
