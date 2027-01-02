# Build, run, and validate

Install CMake 3.25 or newer, Conan 2, Ninja, and a C++20 compiler. On Windows, use an x64 Visual Studio Developer Command Prompt and a Conan host profile that matches the compiler and architecture. Use `conan profile detect` if you need a default profile. For localized MSVC installations, run `chcp 65001` so Ninja can read the compiler's header dependency output. The checked-in CI workflow shows the SDK and package settings for its full Windows and Ubuntu builds. [Repository build instructions](../README.md) · [CI workflow](../.github/workflows/ci.yml)

## Configure and build

Run these commands from the repository root.

```sh
git submodule update --init --recursive
conan install . -of out/build/debug/conan -s:h build_type=Debug -s:h compiler.cppstd=20 -c tools.cmake.cmaketoolchain:generator=Ninja --build=missing "--build=dylib/*"
cmake --preset debug -DBUILD_TESTING=ON -DBUILD_EXAMPLES=ON
cmake --build --preset debug --parallel
```

The preset reads the Conan toolchain from `out/build/debug/conan` and installs to `out/install/debug`. For Release, use the `release` preset and paths and pass `-s:h build_type=Release`. Rerun Conan when the dependency list, profile, or build configuration changes. The `dylib` build flag ensures the package provides the filesystem overloads used by the plugin loader. [CMakePresets.json](../CMakePresets.json) · [Conan dependencies](../conanfile.txt)

If configure stops in `ThirdParty`, check the recursive submodules and the prerequisites for the targets enabled in your checkout. Selecting OpenGL in the launcher chooses a runtime plugin. The CMake files control the targets configured at build time. [Top-level CMake](../CMakeLists.txt) · [Engine targets](../Source/CMakeLists.txt)

## Run framework and asset tests

```sh
cmake --build --preset debug --target GameFramework_Tests RenderPlugin_GL_Tests
ctest --preset debug -LE graphics --no-tests=error
```

CTest adds the required DLL directories to each test process's `PATH` on Windows. The [framework suite](../Source/GameFramework/Tests/CMakeLists.txt) covers interning, registered categories, virtual files, material JSON and cache behavior. Run `GameFramework_Tests` directly as well, with the directory containing GameFramework.dll on PATH on Windows. The [renderer test executable](../Source/RenderPlugin_GL/Tests/CMakeLists.txt) exposes a separate `GLSLReader_Tests` CTest entry for context-free source reading. Use `ctest --preset debug -N -V` to inspect the registered executables and working directories.

## Stage and smoke-test the OpenGL examples

The full CTest suite includes [renderer tests](Render/OpenGL.md) that open GLFW windows. Run `ctest --preset debug -L graphics` for those tests alone. CI selects Mesa llvmpipe on Windows and Linux. When `GALLIUM_DRIVER=llvmpipe`, the context test checks the actual driver name reported by `GL_RENDERER`.

The [Windows CI job](../.github/workflows/ci.yml) verifies the SHA-256 digest of the pinned [Mesa Windows build](https://github.com/pal1000/mesa-dist-win/releases/tag/26.3.3) and extracts only the x64 `opengl32.dll` and `libgallium_wgl.dll` beside `RenderPlugin_GL_Tests.exe`. The installed engine uses the system driver. Linux CI uses Mesa with Xvfb. Both jobs still create real GLFW windows.

In PowerShell, install from the repository root and launch from the staged `Bin` directory. This is the working directory used to find the renderer's built-in shaders.

```powershell
cmake --install out/build/debug
Set-Location out/install/debug/Bin
.\Launcher.exe .\Examples\SimpleGame .\GlfwWindowPlugin .\RenderPlugin_GL
.\Launcher.exe .\Examples\Hello3D .\GlfwWindowPlugin .\RenderPlugin_GL
```

- In `SimpleGame`, check that both windows draw their own background and rectangle. Resize a window, minimize and restore it, and confirm rendering resumes.
- In `Hello3D`, check the 3D view, keyboard movement, and mouse look. Restart after each shader edit. A missing or invalid custom shader should select the magenta fallback while other materials continue rendering.
- Check clean exit and review any new OpenGL diagnostics from the launcher. These checks require a window system and an OpenGL 4.3 core driver with `GL_ARB_shader_draw_parameters` and vertex-stage shader storage. [OpenGL setup and diagnostics](Render/OpenGL.md)

The pull-request workflow builds Release on Windows and Ubuntu, runs CTest, and checks installation. The interactive examples exercise the rendering and window lifecycle on the machine used for the smoke test. [CI workflow](../.github/workflows/ci.yml)
