# Virtual file system

The virtual file system opens a text or binary stream from a game-facing path such as `config/display.cfg`. A mount connects a virtual prefix such as `config` to a backing directory. Code that opens the file can keep using the same path when another directory supplies an override. [FileManager.hpp](../Source/GameFramework/Files/FileManager.hpp) · [MountPoint.hpp](../Source/GameFramework/Files/MountPoint.hpp)

**File-reading rule.** Game and engine code must read file contents through the framework's file interfaces. For virtual paths, use `GetFileManager().OpenReadText()` or `OpenReadBinary()`. Keep direct standard-library file reads inside `StandardFileStream.cpp`, which provides the disk-backed text and binary streams. Use `std::filesystem::path` to represent paths. [FileManager.hpp](../Source/GameFramework/Files/FileManager.hpp) · [StandardFileStream.cpp](../Source/GameFramework/Files/StandardFileStream.cpp)

## Interfaces and ownership

| Interface | Responsibility |
| --- | --- |
| [`IFileManager`](../Source/GameFramework/Files/FileManager.hpp) | Takes ownership of mounts registered with `Mount()` and resolves virtual paths for the four `OpenRead…()` and `OpenWrite…()` operations. `GetFileManager()` provides the shared instance. |
| [`IMountPoint`](../Source/GameFramework/Files/MountPoint.hpp) | Supplies files from a backing location. It answers existence queries, opens streams, and exposes file enumeration. `CreateDirectoryMountPoint()` provides a disk directory implementation. |
| [`IFileStream`](../Source/GameFramework/Files/FileStream.hpp) and its reader and writer interfaces | Expose the opened path and stream position, plus text or binary I/O. Each open returns a uniquely owned stream. |

The file manager mounts the process working directory at `/` when it first initializes. Launching the installed engine from `Bin` puts directories such as `RenderPluginGLData` beneath that root. In the asset system, loading a database also mounts its directory at `/`, so the loader can open the virtual paths listed in its manifest. [FileManager.cpp](../Source/GameFramework/Files/FileManager.cpp) · [Assets and caches](Assets.md)

## How a path resolves

1. The file manager chooses the mount group with the most leading path components in common with the requested path. If no group matches, it uses the root group. It removes the matched components before passing the remaining path to the mounts.
2. Within that group, it checks mounts from newest to oldest and opens the file through the first mount that reports it exists. Remounting the same backing path at the same prefix replaces its existing entry in place.
3. If the file is absent from every mount in the selected group, the open returns an empty pointer. Lookup ends at that group. An empty input path or a disk stream that fails to open can raise an exception.

The prefix comparison currently counts shared components even when only part of the mount prefix matches. With only a `config/presets` group registered, a lookup of `config/display.cfg` can select that group by matching the first component and try opening `display.cfg` inside it. Register directories under the same prefix when you want an ordered override and fallback. [FileManager.cpp](../Source/GameFramework/Files/FileManager.cpp) · [StandardFileStream.cpp](../Source/GameFramework/Files/StandardFileStream.cpp)

## Example with a base directory and an override

Before mounting, put `display.cfg` and `defaults.cfg` in `BaseConfig` and put a second `display.cfg` in `UserConfig`. Both directories are relative to the process working directory in this example.

```cpp
#include <Files/FileManager.hpp>
#include <string>

void ReadDisplayConfig()
{
  auto & files = GameFramework::GetFileManager();
  files.Mount("config", GameFramework::CreateDirectoryMountPoint("BaseConfig"));
  files.Mount("config", GameFramework::CreateDirectoryMountPoint("UserConfig"));

  if (auto reader = files.OpenReadText("config/display.cfg"))
  {
    std::wstring firstLine;
    reader->ReadLine(firstLine);
  }
}
```

| Virtual path | Result |
| --- | --- |
| `config/display.cfg` | Opens `UserConfig/display.cfg` because `UserConfig` was mounted last. |
| `config/defaults.cfg` | Opens `BaseConfig/defaults.cfg` because the first mount does not contain that file. |
| `config/missing.cfg` | Returns an empty pointer because neither mount contains that file. |

Use the opened stream's `FullPath()` to see which backing file won. The framework file tests exercise mounted reads, writes, nested prefixes, and missing files. [FileManager tests](../Source/GameFramework/Tests/Test_Files.cpp)

## Read and write streams

- **Text.** Use `OpenReadText()` with `ReadLine()`, `ReadChar()`, or `PeekChar()`. Pass an empty string to `ReadLine()` each time. An empty line can return zero characters. Use `OpenWriteText()` with `WriteLine()` or `WriteChar()` to write text.
- **Binary.** Use `OpenReadBinary()` and pass a buffer to `Read()`. Use the returned byte count to process the bytes actually read. You can reuse a fixed-size buffer for large files, and `Seek()` and `Tell()` support access by stream position. Use `OpenWriteBinary()` with `Write()` to write bytes.

Virtual writes use the same mounted lookup and existence check as reads. To create a new disk file, use a physical-path writer such as `OpenBinaryFileWrite()` or `OpenTextFileWrite()` with an existing parent directory. The standard writers replace the previous contents when they open an existing file. Call `Flush()` on a writer before another stream reads the changes. [FileStream.hpp](../Source/GameFramework/Files/FileStream.hpp) · [FileManager.cpp](../Source/GameFramework/Files/FileManager.cpp) · [StandardFileStream.cpp](../Source/GameFramework/Files/StandardFileStream.cpp)

### Read a struct

For a struct stored in a file, declare and implement the static read method for its format. For a type named `T`, the stream helpers accept these forms.

| Format | Static method |
| --- | --- |
| Binary | `std::size_t ReadBinary(GameFramework::IBinaryFileReader & stream, T & value)` |
| Text | `std::size_t ReadText(GameFramework::ITextFileReader & stream, T & value)` |

Call `reader->ReadValue(value)` to dispatch to the matching method. Implement the parser in that method. Read and validate fields in the order the file format defines, handle short reads, and return the amount consumed on success. For a binary format, read fields with the sizes and byte order specified by the format so the file layout is independent of the struct's padding and compiler layout. A type that supports saving can provide the corresponding `WriteBinary()` or `WriteText()` for `WriteValue()`. [FileStream.hpp](../Source/GameFramework/Files/FileStream.hpp)

## When a directory mount sees changes

A directory mount builds its file index when it is created. Reopening an indexed file reads its current contents, so edits to a file already present can be picked up on the next open. An indexed file that has been removed fails the existence check and lookup can continue to an older mount in the group. For newly added files, recreate the directory mount and register it again at the same prefix to rebuild the index. The directory implementation's `ListFiles()` returns the paths in that index. [DirectoryMountPoint.cpp](../Source/GameFramework/Files/DirectoryMountPoint.cpp)

## Remote files as an extension

The current implementation provides disk directory mounts. A remote backend can implement `IMountPoint`, register at a virtual prefix, and use a remote file index for `Exists()` and `ListFiles()`. Its open methods would return the same framework readers that callers already use for local files. The backend would define how readers handle missing files, network failures, file size, and seeking. [MountPoint.hpp](../Source/GameFramework/Files/MountPoint.hpp) · [FileStream.hpp](../Source/GameFramework/Files/FileStream.hpp)

Mount lookups and reads are synchronous through the current interfaces. A remote mount can prefetch files off the launcher thread and serve reads from a local cache to keep network latency out of gameplay. [FileManager.cpp](../Source/GameFramework/Files/FileManager.cpp) · [Launcher loop](../Source/Launcher/main.cpp)
