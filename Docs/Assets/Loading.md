# Asset loading sequences

[GameFramework/Assets](../../Source/GameFramework/Assets) owns asset metadata, lookup indexes, and the cache registry. An `Asset` holds a UUID, type, and virtual path. [Source/Assets](../../Source/Assets) is the home for concrete asset data types and their loading and caching implementations. The same architecture can accommodate sound, textures, materials, meshes, and other data. Each concrete type defines how to read its source and what a ready result contains. Consumers own downstream resources such as GPU textures or audio playback objects.

## Structure and class responsibilities

The metadata registry answers which asset an identifier refers to. The cache registry answers which implementation loads a requested C++ data type. Keeping these lookups separate lets callers resolve an asset before choosing how to use it.

```mermaid
classDiagram
    direction LR
    class AssetsRegistry
    class Asset {
        UUID
        AssetType
        virtual path
    }
    class AssetSlot
    class AssetCacheRegistry
    class IAssetCache {
        <<interface>>
        Load()
        Get()
    }
    class IAssetData {
        <<interface>>
        IsReadyToUse()
    }
    class MaterialAssetCache
    class TextureAssetCache
    class MaterialAsset
    class TextureAsset
    class FileManager

    AssetsRegistry "1" *-- "0..*" Asset : owns metadata
    AssetsRegistry ..> FileManager : mounts database directory
    AssetSlot --> "0..1" Asset : borrows
    AssetSlot ..> AssetsRegistry : resolves identifiers
    AssetCacheRegistry "1" *-- "0..*" IAssetCache : owns installed caches
    IAssetCache ..> Asset : reads metadata during a call
    IAssetCache ..> IAssetData : returns shared ownership
    IAssetCache <|.. MaterialAssetCache
    IAssetCache <|.. TextureAssetCache
    IAssetData <|.. MaterialAsset
    IAssetData <|.. TextureAsset
    MaterialAssetCache --> MaterialAsset : caches parsed data
    TextureAssetCache --> TextureAsset : caches decode results
    MaterialAsset ..> FileManager : reads source
    TextureAsset ..> FileManager : reads source
```

| Class | Purpose and lifetime |
| --- | --- |
| [Asset](../../Source/GameFramework/Assets/Asset.hpp) | Identifies a registered asset. The UUID gives callers a stable identifier to store, the type describes the manifest entry, and the virtual path gives a loader the address it opens. |
| [AssetsRegistry](../../Source/GameFramework/Assets/AssetsRegistry.hpp) | Owns database metadata and indexes it by UUID, path, and type. Lookups return pointers into the registry's storage. Their lifetime depends on the database staying registered. |
| [AssetSlot](../../Source/GameFramework/Assets/AssetSlot.hpp) | Holds a reference to a selected asset of a required manifest type. It resolves identifiers through the registry and serializes the selection as a UUID. The slot borrows its metadata pointer. |
| [AssetCacheRegistry](../../Source/GameFramework/Assets/AssetCache.hpp) | Owns installed cache instances and exposes them by their concrete C++ data type. This lets multiple consumers reuse one cache instance. The manifest's `AssetType` is a separate classification. |
| `IAssetCache` | Provides the common load and lookup API. Concrete caches decide when to read, how to reuse results, and what happens while a load is pending. |
| `IAssetData` | Provides a readiness query for concrete loaded data. Callers hold results through shared pointers and use the concrete type to access the payload. |
| [IFileManager](../../Source/GameFramework/Files/FileManager.hpp) | Resolves virtual paths against mounted sources and opens streams. The concrete loader interprets the bytes it reads. |

Typed cache operations require `ReadableAsset<T>`. The concept requires public inheritance from `IAssetData` and a public static `T::Read(path)` that returns `std::shared_ptr<T>`. The path is a virtual file system path. Caches can use additional loading operations to implement their scheduling policy.

The diagram includes the existing material and texture classes as examples. Each cache manages its own result entries, while its matching data class represents the loaded payload. The texture cache stores futures so consumers can share one decode. Other asset types can use the same registry and interfaces with their own payload and loading policy.

## Register a database and resolve an asset

Hello3D loads the `Hello3D_Data` directory beside its game library. The [example manifest](../../Examples/Hello3D/Data/.assetList) has a header followed by semicolon-delimited UUID, type, and virtual path columns.

```mermaid
sequenceDiagram
    participant Game as Hello3D
    participant Registry as AssetsRegistry
    participant Files as FileManager
    Game->>Registry: LoadDatabase(Hello3D_Data)
    Registry->>Registry: Canonicalize directory and read .assetList
    Registry->>Files: Mount directory at /
    Registry->>Registry: Index metadata by UUID, path, and type
    Game->>Registry: GetAsset(material virtual path)
    Registry-->>Game: Borrowed Asset pointer
    Game->>Game: Store material UUID
```

- Path lookup takes the last registered entry for that exact path. UUID lookup uses the first indexed entry when UUIDs collide. Use unique UUIDs for distinct assets.
- Opening bytes is a separate lookup. The file manager chooses the longest matching mount prefix and checks directories at that prefix in reverse mount order. The UUID identifies the cache entry. The current mounts determine which file supplies its bytes.
- `AssetSlot` holds a borrowed pointer to an asset of the required type. A failed lookup or type mismatch leaves the previous slot value in place. Binary slots serialize the UUID and resolve it through the registry when read. [AssetSlot.cpp](../../Source/GameFramework/Assets/AssetSlot.cpp)

## Resolve, load, and use an asset

Launcher creates an Assets registration scope before loading plugins. The scope exclusively owns the shared material and texture registrations in the framework cache registry. Startup fails if either registration already exists. Keep both registrations in place for the lifetime of the scope. The registry keys caches by their concrete data type. The caller supplies the requested type when it chooses a cache. Looking up metadata does not load bytes or select a concrete loader.

```mermaid
sequenceDiagram
    participant Consumer
    participant Registry as AssetsRegistry
    participant Caches as AssetCacheRegistry
    participant Cache as Concrete asset cache
    participant Loader as Concrete asset loader
    participant Files as FileManager
    Consumer->>Registry: Find metadata by UUID or virtual path
    Registry-->>Consumer: Borrowed metadata or empty result
    opt Metadata is available
        Consumer->>Caches: Find the cache for the requested data type
        Caches-->>Consumer: Borrowed cache or empty result
        opt Cache is available
            Consumer->>Cache: Load using the metadata
            opt Cache needs to load the asset
                Cache->>Loader: Load from the metadata's virtual path
                Loader->>Files: Open and read source bytes
                Loader-->>Cache: Produce or schedule a typed result
            end
            Cache-->>Consumer: Shared data or empty result
        end
    end
```

`IAssetCache` provides typed `Load` and `Get` calls. `Load` takes an async preference. The concrete cache controls scheduling, readiness, retry, and refresh. The framework exposes no common reload or eviction operation. Asset metadata and the returned data have separate lifetimes. The registry owns the metadata, and the caller can keep loaded data alive through its shared pointer. [AssetCache.hpp](../../Source/GameFramework/Assets/AssetCache.hpp)

## OpenGL example

Material JSON and decoded textures are the current concrete examples in this module.

### Load a material and draw a textured cube

The OpenGL plugin looks up the shared caches by their data types. All its outputs share the CPU cache entries. Each OpenGL context has its own texture palette. For the material fields and upload backends, see [Texture palettes](../Render/TexturePalette.md).

```mermaid
sequenceDiagram
    participant GL as OpenGL pipeline
    participant Registry as AssetsRegistry
    participant Materials as MaterialAssetCache
    participant Files as FileManager
    participant Textures as TextureAssetCache
    participant Decode as Decode worker
    GL->>Registry: Find material metadata by virtual path
    GL->>Materials: Load material synchronously
    opt UUID absent from cache
        Materials->>Files: Open and read material JSON
        Materials->>Materials: Parse and cache the result
    end
    Materials-->>GL: Parsed material or empty result
    GL->>GL: Select shader variant and link program
    GL->>Registry: Find texture metadata by virtual path
    GL->>GL: Look for UUID in the context palette
    opt GPU texture absent
        GL->>Textures: Load image asynchronously
        opt UUID absent from cache
            Textures->>Files: Open and read bytes on caller thread
            Textures->>Decode: Start decode with owned bytes
        end
        Textures-->>GL: Decoded image if ready, otherwise empty
        alt Image is ready
            GL->>GL: Upload pixels to context palette
        else Result is empty
            GL->>GL: Draw with fallback and retry lookup on a later draw
        end
    end
```

The launcher thread handles normal registry lookups, virtual file reads, and GL uploads. Material loads are synchronous even when the caller passes the common cache interface's async flag. For textures, only the decode goes to a worker. A synchronous texture load decodes on the caller when it creates the entry, or waits for an existing decode. Texture `Get` polls an existing entry and returns empty for an absent, pending, or failed result. CPU data is returned in a `shared_ptr`. A view from `TextureAsset::Pixels()` borrows storage from that image. [MaterialAssetCache.cpp](../../Source/Assets/MaterialAssetCache.cpp) · [TextureAssetCache.cpp](../../Source/Assets/TextureAssetCache.cpp) · [TextureAsset.cpp](../../Source/Assets/TextureAsset.cpp)

### Reload an OpenGL material

```mermaid
sequenceDiagram
    participant Launcher
    participant GL as GL device, scene, and pipeline
    participant Cache as MaterialAssetCache
    participant Files as FileManager
    Launcher->>GL: Invalidate render cache
    GL->>Cache: Reload material by asset
    Cache->>Files: Read current material JSON
    Cache->>Cache: Replace UUID entry with the read result
    Cache-->>GL: Parsed material or empty result
    alt Material parsed and candidate program links
        GL->>GL: Replace program and texture settings
    else Parse or link fails
        GL->>GL: Retain current program and texture settings
    end
```

## Current failure and teardown behavior

| Event | Current sequence and outcome |
| --- | --- |
| Material open or parse fails | The material reader logs the error and returns empty. The cache stores that result. Repeated `Load` calls reuse it until an explicit `Reload`. |
| Renderer invalidates a material | The launcher forwards the signal to the devices. The GL scene asks existing pipelines to reload. `Reload` reads the file again and replaces the shared cache entry, including on failure. A pipeline replaces its program and texture settings only after successful linking. A failed parse therefore leaves an already working pipeline drawing with its old settings, while a new pipeline sees the empty cached entry. |
| Texture read returns no bytes or decoding fails | The shared result is empty for the life of the texture cache. A draw can fall back while decoding is pending or after a failure. Material invalidation does not evict decoded images or refresh uploads for the same texture UUID. |
| Texture opening throws | The first texture `Load` reads bytes before publishing the future. An open exception escapes that call and can reach the launcher render loop. The cache's future result handler only observes failures after a future has been created. |
| A virtual path extends a matching mount prefix | The prefix loop currently uses an OR condition. It can dereference the shorter path's end iterator before either loader receives a reader. |
| Database is deleted | The registry removes UUID and path references and destroys the metadata. Borrowed pointers into that database become invalid. The current implementation also leaves stale entries in the type index and can leave an empty bucket that asserts on path lookup in Debug. The mount and CPU cache entries survive database deletion. |
| OpenGL plugin shuts down | Devices release their context-specific state first. After plugin teardown, the Assets registration scope removes the CPU caches it installed. Destruction of the texture cache releases its futures and waits for outstanding async decodes. |

The framework's [asset tests](../../Source/GameFramework/Tests/Test_Assets.cpp) exercise database registration and path overrides. They do not exercise mount-prefix exhaustion, texture open exceptions during a draw, or what a new pipeline sees after a failed material reload.
