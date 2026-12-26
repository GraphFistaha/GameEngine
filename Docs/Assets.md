# Assets and caches

Get an asset's metadata from the registry and request its loaded data from the cache. An `Asset` identifies the resource by UUID, type, and virtual path. A concrete `IAssetData` knows how to read the resource and owns the data it reads. The cache creates and loads these objects on behalf of callers. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)

## What each interface is for

| Interface or type | Responsibility |
| --- | --- |
| [`Asset`](../Source/GameFramework/Assets/Asset.hpp) | Holds a catalog entry with its UUID, `AssetType`, and virtual path. |
| [`AssetsRegistry`](../Source/GameFramework/Assets/AssetsRegistry.hpp) | Owns catalog entries loaded from `.assetList` and indexes them by UUID, virtual path, and type. |
| [`AssetSlot`](../Source/GameFramework/Assets/AssetSlot.hpp) | Holds a borrowed reference to an `Asset` of an expected type. A cube uses a slot for its material. |
| [`IAssetData`](../Source/GameFramework/Assets/Asset.hpp) | Defines the readiness check for loaded data. Each concrete type implements its own read method and owns the resulting runtime data. |
| [`IAssetCache`](../Source/GameFramework/Assets/AssetCache.hpp) | Lets callers request shared runtime data for an `Asset`. The concrete cache controls loading, reuse, and eviction. |
| [`AssetCacheRegistry`](../Source/GameFramework/Assets/AssetCache.hpp) | Owns registered caches and finds them by the C++ type of the data they cache. |

## Request and reuse loaded data

1. Look up the catalog entry with `GetAssetsRegistry().GetAsset(uuid)` or its path overload and handle a missing entry. Find the concrete cache with `GetAssetCacheRegistry().Get<CacheType>()`. [AssetsRegistry.hpp](../Source/GameFramework/Assets/AssetsRegistry.hpp) · [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)
2. Call `cache->Load<DataType>(asset)` to request the loaded resource. A cache can look up the UUID and return a shared reference to a resource it already holds. On a miss, the cache uses the asset's path to open a stream through the file manager, creates the concrete data object, and calls its read method. [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp) · [Virtual file system](VirtualFileSystem.md)
3. Use the data once it is ready. The concrete cache defines what `Load()` returns on failure or while a read is pending, and how it handles the `async` argument. `Get<DataType>(asset)` is the lookup for data already in the cache. Reuse avoids repeating file reads, decoding, or resource creation for each caller. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)

### Make room with LRU eviction

A concrete cache can track how recently each entry was used and maintain a budget for loaded data. If a new asset fits the budget on its own, check whether there is enough room before allocating its payload. Evict the least recently used entries that have no active consumers until the payload fits. For example, with a 64 MiB budget and 52 MiB resident, a 20 MiB asset needs at least 8 MiB reclaimed before loading.

Removing a cache entry releases the cache's `shared_ptr`. The payload stays alive while a caller holds another reference, so count only memory you can reclaim. If the payload exceeds the total budget, or active resources leave too little reclaimable memory, the cache reports that the load cannot fit. LRU is a policy a concrete cache can implement using the shared-data interface. [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp)

## How long metadata and loaded data live

`LoadDatabase(path)` reads a directory's `.assetList`. Each row after the header records a UUID, type, and virtual path, separated by semicolons. The registry mounts the directory at `/` and owns its `Asset` objects until the database is deleted or the registry is destroyed. Path lookup returns the latest registered asset at that path. [AssetsRegistry.cpp](../Source/GameFramework/Assets/AssetsRegistry.cpp) · [Hello3D manifest](../Examples/Hello3D/Data/.assetList)

Pointers from `GetAsset()` and `AssetSlot::GetAsset()` are borrowed. A `shared_ptr<IAssetData>` keeps the loaded resource alive through its last owner, independently of the catalog entry. Clear borrowed references before deleting a database. When scheduling a read, copy the UUID or path if the job needs it after the metadata can be released. The current `DeleteDatabase()` leaves the directory mounted and leaves stale entries in the type index used by `GetAssetsByType()`. Keep databases loaded for the session when relying on that index. [AssetsRegistry.cpp](../Source/GameFramework/Assets/AssetsRegistry.cpp) · [AssetSlot.cpp](../Source/GameFramework/Assets/AssetSlot.cpp)

## Add a new asset type

1. **Choose a manifest category.** Use an existing `AssetType` when it describes the file. A new audio format, for example, can use `AssetType::Audio`. A new shared category requires updating the enum and the name-to-type and type-to-name conversions. Follow the project approval rules for changes to public framework APIs. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [Asset type conversions](../Source/GameFramework/Assets/Utils.cpp) · [Contributor guide](../AGENTS.md)
2. **Register and stage a file.** Add a stable UUID, the category name, and the path to the game's `.assetList`. Stage the manifest and the referenced file together, then load the directory with `LoadDatabase()`. [Hello3D manifest](../Examples/Hello3D/Data/.assetList) · [Hello3D install rules](../Examples/Hello3D/CMakeLists.txt)
3. **Implement the data type in the subsystem that uses it.** Implement `IAssetData::IsReadyToUse()` and the read method for the format. The file streams' `ReadValue()` helpers support static `ReadText(stream, object)` and `ReadBinary(stream, object)` methods. Provide `WriteText()` or `WriteBinary()` when the type supports saving. Own the decoded data or resource handles in the concrete object and report readiness once reading and initialization have succeeded. [Asset.hpp](../Source/GameFramework/Assets/Asset.hpp) · [FileStream.hpp](../Source/GameFramework/Files/FileStream.hpp)
4. **Give the cache responsibility for creating the data.** Add or extend a concrete `IAssetCache` with `LoadBase()` and `GetBase()`. Declare its `CachedAsset` alias as the concrete data type so the subsystem can register it with `ConstructCache<CacheType>()`. Have callers request the data from that cache. Release outstanding data references and destroy the cache before shutting down the resources it depends on. [AssetCache.hpp](../Source/GameFramework/Assets/AssetCache.hpp) · [AssetCache.cpp](../Source/GameFramework/Assets/AssetCache.cpp)

## OpenGL material example

`Hello3D` passes the UUID for `Materials/Cube2.mat` to a cube. The cube's material slot resolves it to metadata. In OpenGL, `Scene3D` keeps a separate map of material pipelines by path for each screen device. On first use, the cube pipeline reads the one-line material file, opens the OpenGL variant `Shaders/Cube2.gl.frag`, and links it with the built-in cube vertex shader. The pipeline owns the linked program for that device. [Hello3D source](../Examples/Hello3D/dllmain.cpp) · [Cube2.mat](../Examples/Hello3D/Data/Materials/Cube2.mat) · [CubePipeline.cpp](../Source/RenderPlugin_GL/Render3D/CubePipeline.cpp) · [OpenGL implementation](Render/OpenGLImplementation.md)

## Installed paths

| Data | Installed location | Runtime lookup |
| --- | --- | --- |
| OpenGL built-in shaders | `Bin/RenderPluginGLData/Shaders` | Virtual paths relative to the root mounted from the launcher working directory. Start the installed launcher from `Bin`. |
| `Hello3D` database, materials, and shaders | `Bin/Examples/Hello3D_Data` | The game's factory passes the library directory to the game, which loads the neighboring `Hello3D_Data` directory. The standard Windows install places the plugin in `Bin/Examples`. |

The install rules use `TARGET_ASSETS_DIRECTORY` to stage the source directories. Preserve these relative paths when adding assets or changing packaging. [Asset install helper](../Source/assets.cmake) · [OpenGL install rules](../Source/RenderPlugin_GL/CMakeLists.txt) · [Hello3D install rules](../Examples/Hello3D/CMakeLists.txt)
