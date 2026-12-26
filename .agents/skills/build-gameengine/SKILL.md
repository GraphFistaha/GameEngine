---
name: build-gameengine
description: Configure and build this GameEngine checkout with CMake and Conan, run its framework tests, or stage binaries for a local smoke test. Use for build requests and build failure diagnosis in this repository.
---

# Build GameEngine

Run from the repository root. Read the root CMakeLists.txt for build options and AGENTS.md for validation expectations.

## Choose a build directory

- Honor the requested configuration and targets. Reuse an existing CMake cache if it points to this checkout and matches the generator, compiler, architecture, and configuration. On Windows, the existing Visual Studio folder may be out/build/x64-Debug. Use a separate directory when switching toolchains or configurations.
- For MSVC with Ninja, run configure and build in an x64 Visual Studio developer shell. In a regular PowerShell session, use Visual Studio's VsDevCmd.bat to initialize the environment and run CMake in that same cmd session. An absolute cl.exe path in the cache does not supply the compiler environment.
- For a fresh configure, check that CMake, Conan 2, Ninja, and a C++20 toolchain are available. Initialize any missing build submodules with git submodule update --init --recursive. If Conan reports a missing default profile, inspect conan profile list and run conan profile detect with the intended compiler environment. Reuse existing profiles where possible.

## Configure and build

For a fresh single-configuration Ninja Debug build on Windows, use:

~~~powershell
cmake -S . -B out/build/ninja-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_INSTALL_PREFIX=out/install/ninja-debug
cmake --build out/build/ninja-debug --parallel
~~~

For a fresh Linux build, select GCC or Clang before the first configure and use a Conan profile that matches. The GLFW plugin uses the X11 native API on Linux, so use an X11-enabled GLFW package and provide X11 development headers. For this build, enable position-independent code so static project dependencies can link into shared plugins.

~~~sh
cmake -S . -B out/build/linux-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_INSTALL_PREFIX="$PWD/out/install/linux-debug" \
  -DCMAKE_POSITION_INDEPENDENT_CODE=ON
cmake --build out/build/linux-debug --parallel
~~~


Stop and diagnose a failed command before running the next one. Use --target to build only the requested targets. Pass -DBUILD_EXAMPLES=OFF only when the build should exclude example plugins. When using an existing multi-config build, pass --config to build and install.

When adding a Conan dependency, check the installed compiler toolset against the Conan profile and compile a minimal consumer of the published CMake target before changing project call sites. Confirm that the target supplies every header required by its public includes. Install any missing header dependency through Conan and verify the full project graph.

CMake runs Conan during configure. If dependencies changed, check the build directory's copied conanfile.txt against the root file. The root configure copies it only when the destination is missing. Use a fresh build directory or refresh the generated copy before reconfiguring. Check the first dependency or compiler error before changing build settings.

## Verify the requested result

- For framework tests, build GameFramework_Tests. With Ninja on Windows, run out/build/ninja-debug/Source/GameFramework/Tests/GameFramework_Tests.exe directly. Adapt the path to the selected build and configuration. On Windows, prepend the directory containing the matching GameFramework.dll to PATH for the test process. With Ninja this is the build directory under Source/GameFramework, one level above Tests. The current top-level CTest discovery may report zero tests, and the framework registration points at the library. Neither verifies the Catch2 suite.
- For an integration smoke test, build the launcher and plugins, then use cmake --install on the same build tree to stage binaries and assets. Follow AGENTS.md for the launch command and working directory. The asset helper embeds the configured CMAKE_INSTALL_PREFIX in its destination, so an install-time --prefix only relocates the binaries. Use the configured prefix or copy the generated asset directories into the matching locations in the alternate staging tree.
- On Linux, run out/build/linux-debug/Source/GameFramework/Tests/GameFramework_Tests. If the dynamic loader cannot find libGameFramework.so, add the matching build output directory to LD_LIBRARY_PATH for that invocation.
- For a Linux graphics smoke test, use an X11 display and the renderer's graphics driver and shader compiler. Run Launcher from the installed Bin directory so it sees RenderPluginData. The shared libraries install under Lib and Lib/Examples, so point the launcher at those plugin locations and add Lib to LD_LIBRARY_PATH if needed. For Hello3D, stage Bin/Examples/Hello3D_Data beside the game library under Lib/Examples, where the game looks for it. SimpleGame does not need this extra asset staging.
- After changing a virtual interface, clean-rebuild the framework and its consumers if the existing build has incomplete header dependency records. An incremental link can otherwise mix incompatible vtable layouts.
- If an incremental MSVC/Ninja build emits raw localized include-trace lines, inspect a representative object with `ninja -t deps`. A populated object with zero recorded headers indicates broken dependency tracking. Clean-rebuild the launcher, framework, plugins, and examples together before staging an integration check with that cache.
- Report the build directory, configuration, targets, and test results. Identify any blocked step by its actual error.
