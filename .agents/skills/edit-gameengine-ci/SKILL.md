---
name: edit-gameengine-ci
description: Edit, validate, or diagnose GameEngine GitHub Actions workflows, including Windows and Linux builds, Conan dependencies, Vulkan SDK setup, CTest, and install checks.
---

# Edit GameEngine CI

Start with `.github/workflows/ci.yml` and `AGENTS.md`. Check `CMakePresets.json`, `conanfile.txt`, and the affected CMake targets or test registrations when changing the build. Use the existing `build-gameengine` skill for local build and test commands.

## Build and test contracts

- Initialize `ThirdParty/RHI` recursively by path. The current tree also has a `ThirdParty/rectpack2D` gitlink without a URL in `.gitmodules`. Check the current gitlinks and submodule metadata before switching to repository-wide recursive checkout.
- Set up the x64 MSVC developer environment before detecting the Windows Conan profile. On Linux, GLFW must expose X11, and Conan's system package installation needs permission to install the corresponding development packages on the runner.
- Keep the Conan generator, build type, and output directory aligned with the CMake preset. The Release preset reads `out/build/release/conan/conan_toolchain.cmake`. Verify runner availability and action inputs when changing tool versions. Confirm LunarG offers the selected SDK installer for each platform. The Vulkan SDK and Conan Vulkan packages have separate roles in this build.
- The full build includes the launcher, plugins, and examples. Run `ctest --preset release --no-tests=error` with testing enabled. Verify that CTest invokes `GameFramework_Tests`. Its Windows test registration prepends the framework DLL directory to PATH.
- Keep the CMake install check for changes that affect staging. Check the configured install directory when testing asset changes because the asset helper computes destinations at configure time. A successful install verifies staging. A graphics smoke test also requires a display, a compatible driver, and the shader compiler.

## Validate changes

Run `actionlint` when available. Otherwise parse the workflow YAML and inspect the Actions expressions, matrix entries, action inputs, and commands for each affected runner shell. Confirm workflow triggers and token permissions still match the requested behavior. For build changes, exercise the affected preset and tests locally where possible. If diagnosing a hosted failure, start with the first failing step and compare the runner's resolved tools and dependencies with the local environment. Report which runner jobs or local checks actually ran and which remain unverified.
