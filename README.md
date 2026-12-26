# Engine

## Build with CMake and Conan 2

Install CMake 3.25 or newer, Conan 2, Ninja, and a C++20 compiler. On Windows,
run the commands in an x64 Visual Studio Developer Command Prompt. Use a Conan
host profile that matches the compiler and architecture in that prompt. If you
do not have a default profile yet, run `conan profile detect`.
For localized MSVC installations, run `chcp 65001` before configuring and
building so Ninja can read MSVC's header dependency output.

```sh
git submodule update --init --recursive
conan install . -of out/build/debug/conan -s:h build_type=Debug -s:h compiler.cppstd=20 -c tools.cmake.cmaketoolchain:generator=Ninja --build=missing "--build=dylib/*"
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
cmake --install out/build/debug
```

The OpenGL tests open GLFW windows and require a compatible driver and display.
On Linux with Mesa and Xvfb, use `xvfb-run -a ctest --preset debug`.
For tests without a display, use `ctest --preset debug -LE graphics`.

For Release, use `build_type=Release` and replace `debug` with `release` in the
paths and preset names. Pass `-pr:h <profile>` and `-pr:b <profile>` to Conan if
you use named profiles. Rerun Conan when the dependency list or profile changes.
The dylib build flag ensures its binary includes the filesystem overloads
used by the engine. The presets install under `out/install/debug` and `out/install/release`.
