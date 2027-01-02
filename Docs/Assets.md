# Assets and caches

An `Asset` identifies a resource by UUID, registered category and virtual path. Each module defines the concrete representation and reader for its own data. A consumer can read directly through the [virtual file system](VirtualFileSystem.md), use a private cache, or share loaded data through the framework cache interfaces.

## What each interface is for

| Interface or type | Responsibility |
| --- | --- |
| [`Asset`](../Source/GameFramework/Assets/Asset.hpp) | Holds a catalog entry with its UUID, `AssetType`, and virtual path. |
| [`AssetsRegistry`](../Source/GameFramework/Assets/AssetsRegistry.hpp) | Owns catalog entries loaded from `.assetList` and indexes them by UUID, virtual path, and type. |
| [`AssetSlot`](../Source/GameFramework/Assets/AssetSlot.hpp) | Owns an `Asset` of the expected type or an empty value. A cube uses a slot for its material. |
| [`IAssetData`](../Source/GameFramework/Assets/Asset.hpp) | Represents usable data for the shared cache interface. Uncached readers can use ordinary C++ values. The legacy `IsReadyToUse()` query is deprecated. |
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

[AssetTypes.hpp](../Source/GameFramework/Assets/AssetTypes.hpp) declares the shared categories. `AssetType` is an alias for [StringId](StringId.md). The registry registers the built-in names on construction. Reuse an existing category whenever it describes the logical resource. For example, OpenGL uses `AssetTypes::ShaderSource` for both built-in and game shaders.

For custom categories, keep the declarations in the owning module's `AssetTypes.hpp`. A module prefix helps avoid collisions.

```cpp
#include <Assets/AssetTypes.hpp>

namespace MyGame::AssetTypes
{
inline const GameFramework::AssetType Weapon{"MyGame.Weapon"};
}
```

Register the category on the launcher thread before constructing assets or slots and before loading a manifest that uses it.

```cpp
auto & registry = GameFramework::GetAssetsRegistry();
if (registry.RegisterAssetType(MyGame::AssetTypes::Weapon))
{
  registry.LoadDatabase(directory / "MyGame_Data");
}
```

Stage the file alongside the manifest using its exact registered spelling.

```text
uuid;type;path
57d215c1-d077-453a-8953-69826ea73770;MyGame.Weapon;Weapons/Rifle.weapon
```

- Registration is case-sensitive and repeatable. Names remain registered until framework teardown. The empty identifier and literal `Unknown` are reserved.
- Use `IsAssetTypeRegistered(type)` to check a category or `GetAssetType(name)` to resolve text. Unregistered names resolve to `AssetTypes::Unknown`, the empty identifier.
- The loader warns and skips invalid rows. Registering a category later requires deleting and reloading that database to recover skipped rows. Constructing an asset with an unknown category produces empty metadata. A slot created with an unknown category rejects all assignments.
- Implement the reader in the consuming module. Validate input before publishing a value. A shared cache is optional. To add one, implement `IAssetCache`, define its `CachedAsset` alias and pair `ConstructCache<CacheType>()` with `DestroyCache<CacheType>()` before the owning module unloads.

## Picture assets

Register images as `Picture`. [Image](../Source/GameFramework/Render/Textures/Image.hpp) implements `IAssetData` and `BinaryReadable`. Use `Image::ReadBinary(virtualPath)` to decode a whole file, or `reader.ReadValue(image)` to consume the remaining stream. A failed stream read returns zero and preserves the destination. The GL [texture cache](Render/Textures.md) retains uploaded resources per device and releases the temporary CPU image after upload.

## OpenGL material example

[Hello3D](../Examples/Hello3D/dllmain.cpp) uses the UUIDs of two JSON materials. The launcher preloads them through the shared [material cache](../Source/GameFramework/Render/Materials/MaterialCache.cpp). OpenGL groups opaque cubes by resolved shader program per device. See [Materials](Materials.md) for the authoring workflow.

## Installed paths

| Data | Installed location | Runtime lookup |
| --- | --- | --- |
| OpenGL built-in shaders | `Bin/RenderPluginGLData/Shaders` | Virtual paths relative to the root mounted from the launcher working directory. Start the installed launcher from `Bin`. |
| `Hello3D` database, materials, and shaders | `Bin/Examples/Hello3D_Data` | The game's factory passes the library directory to the game, which loads the neighboring `Hello3D_Data` directory. The standard Windows install places the plugin in `Bin/Examples`. |

The OpenGL plugin loads its [built-in shader manifest](../Source/RenderPlugin_GL/Assets/.assetList) before creating devices. Its virtual paths include the `RenderPluginGLData/` prefix and resolve from the launcher's working directory.

The install rules use `TARGET_ASSETS_DIRECTORY` to stage the source directories. Preserve these relative paths when adding assets or changing packaging. [Asset install helper](../Source/assets.cmake) · [OpenGL install rules](../Source/RenderPlugin_GL/CMakeLists.txt) · [Hello3D install rules](../Examples/Hello3D/CMakeLists.txt)

## GLSL source assets

[`GLSLShader`](../Source/RenderPlugin_GL/Shaders/GLSLShader.hpp) owns immutable source text and its `ShaderStage`. The final extension selects vertex (`.vert`), fragment (`.frag`, including `.gl.frag`) or geometry (`.geom`). `ReadText(path)` reads through the file manager and strips a UTF-8 BOM. Unsupported extensions, missing files, short reads, empty text and embedded nulls fail the read. Keep the shader alive while using the `std::string_view` from `GetSource()`. Compilation happens on the rendering device.

The OpenGL plugin owns this reader. Each program attachment validates the category, UUID and path, reads the source, then preprocesses it. The temporary reader dies after preprocessing. The assembled text, stage and diagnostic path live until linking consumes the queue. Linked pipelines remain reusable per device. A fresh attachment rereads the file, while an existing pipeline keeps its program until restart.
