# GameEngine development guide

GameEngine is a C++20 framework built with CMake and Conan 2. Games are shared libraries that link to `GameFramework` and are loaded at runtime by the engine's `Launcher` executable.

## Modules and boundaries

| Path | Responsibility |
| --- | --- |
| `Source/GameFramework/` | Shared framework and public contracts. `GameFramework.hpp` is the umbrella header, and `PluginInterfaces/` defines the game, window, and renderer contracts. The framework also owns input bindings and queues, timing, signals, queued tasks, the virtual file system, the asset registry and cache abstractions, and game-facing scene and primitive types. |
| `Source/Launcher/` | Process entry point and composition of the three plugins. Owns the main loop, windows, input controllers, and per-window render devices. |
| `Source/GlfwWindowPlugin/` | GLFW window lifecycle, event polling, and platform input implementation. Supplies the native surface handles needed by the renderer. |
| `Source/RenderPlugin_RHI/` | Implements the framework's rendering interfaces. Owns the rendering context and implements screen devices, framebuffers, 2D and 3D scenes, primitive renderers, and material and shader caches. Built-in shaders and materials live under `Assets/`. |
| `Examples/` | Runnable game plugins. `SimpleGame` exercises 2D rendering, and `Hello3D` exercises 3D drawing, camera controls, and game-provided materials and shaders. |
| `Source/GameFramework/Tests/` | Catch2 tests for framework utilities, files, and assets. The executable target is `GameFramework_Tests`. |

The launcher, games, and platform plugins share the framework contracts. The launcher loads the three plugins through `LoadPlugin` and their exported `CreateInstance` factories. Keep those factory signatures, export macros, and interface lifetimes stable. Seek approval before changing a public framework API or plugin ABI. Keep GLFW in the window plugin and graphics library types and implementation details in the renderer. Preserve the existing native surface handoff at the window-to-renderer boundary.

## Runtime flow

1. `Launcher` takes the game, window, and render plugin paths in that order. It reads the game's output configuration and creates a window, an input controller, and a screen device for each configured output. Window resize callbacks forward to the corresponding screen device.
2. Each loop iteration updates time, polls window events, generates input events, calls the game's input handler, and drains queued framework tasks. The renderer then runs graphics resource cleanup and transfer processing.
3. For each device whose `BeginFrame` succeeds, the launcher calls the game's `Render` callback and ends the frame. Games work with framework device and scene interfaces. Inside the renderer, CPU-facing scene implementations feed renderer-side state and issue draw commands.
4. The launcher handles input configuration updates, render cache invalidation, and quit signals before calling the game's `Tick`. The current launcher performs this sequence on its main thread.

Use the framework's file manager, asset registry, and cache abstractions for asset changes. The renderer reads `RenderPluginData` relative to the working directory and mounts its shader cache relative to the renderer library. `Hello3D` reads `Hello3D_Data` beside its game library. Preserve those path relationships when changing asset installation or startup.

## Subagent roles

Use these project-local Codex roles when assigning work in the development pipeline. The task-folder rules below apply to all participating subagents.

| Role | Responsibility |
| --- | --- |
| [Explorer](.codex/agents/explorer.toml) | Investigates existing behavior and architecture. May save findings in the assigned task folder. |
| [Architect](.codex/agents/architect.toml) | Designs module and class interactions, records design decisions, and creates compile-ready scaffolding after approval. |
| [Implementer](.codex/agents/implementer.toml) | Implements approved designs and scoped fixes while preserving existing public signatures. Hands test cases and acceptance criteria to QA. |
| [QA](.codex/agents/qa.toml) | Writes and runs contract-based unit and smoke tests. Limits edits to project-owned `Tests/` directories. |
| [Reviewer](.codex/agents/reviewer.toml) | Reviews C++ changes with the `cpp-code-review` skill and reports findings to the role responsible for the affected work. |
| [DevOps](.codex/agents/devops.toml) | Handles build and dependency issues, CI/CD, release packaging, and deployments. |

## Development pipeline

Follow these steps in order for implementation requests.

1. **Investigate.** For delegated investigation, use the [Explorer](.codex/agents/explorer.toml). Use `./Docs` as the project knowledge base. Read the documents relevant to the request and collect the architectural context, existing behavior, and constraints that affect the change.
2. **Plan.** Draft a plan based on the investigation. Use the [Architect](.codex/agents/architect.toml) for design work when needed. Always ask the user implementation questions, even when the request appears straightforward. Incorporate the answers and present the finalized plan. Use one `.task-work/<task>/` folder for the task brief, code sketches, diagrams, architecture notes, and finalized plan. Give each participating subagent the folder path. Among subagents, only the Explorer and Architect may write within the assigned task folder. The Explorer may save investigation findings there, and the Architect may save design materials and plans there. Assign file ownership when both contribute. All other subagents have read-only access to the task folder and relay updates to the coordinating agent. The coordinating agent may maintain the task brief and finalized plan. The Explorer task-folder exception applies to notes and artifacts within that folder. For a substantial plan, write the full plan in Markdown in the task folder and link to it in the conversation with a brief summary. Always wait for explicit user confirmation of that plan before coding. Before creating any new class, including a private implementation class, present its proposed API, explain what it owns and why the existing classes are insufficient, and wait for explicit user approval of the class.
3. **Implement.** Split the work across multiple atomic commits. Each commit must compile independently and change at most 10 files. Always write unit tests and commit them separately from implementation changes. When using subagents, the [Architect](.codex/agents/architect.toml) provides any approved scaffolding, the [Implementer](.codex/agents/implementer.toml) writes feature code and scoped fixes, and [QA](.codex/agents/qa.toml) writes unit tests.
4. **Review.** Review your changes with the [`$cpp-code-review`](.agents/skills/cpp-code-review/SKILL.md) skill. Use the [Reviewer](.codex/agents/reviewer.toml) for delegated review. Fix all issues found in the changes and review the fixes before moving to validation.
5. **Validate.** Use [QA](.codex/agents/qa.toml) for delegated test validation and [DevOps](.codex/agents/devops.toml) for build, dependency, or CI issues. Run the relevant unit tests and verify that they cover the changed behavior and pass. Run smoke tests when appropriate for the affected runtime behavior. Follow the build and validation instructions below and report which checks ran and any gaps.
6. **Update the knowledge base.** During planning, identify articles in `Docs/` that the change may affect. Before completing the task, compare the final changes with the knowledge base and update any affected descriptions, examples, or instructions. Add an article when the change introduces a topic that needs its own guide, and link it from the [GameEngine overview](Docs/Overview.md). Verify the documentation against the final implementation and summarize the updates in the handoff.

## Build and validation

- Use the [`$cpp-code-review`](.agents/skills/cpp-code-review/SKILL.md) skill for review-only C++ requests. The skill also contains the project conventions for C++ changes.
- The top-level CMake configure runs Conan using `conanfile.txt`. Select the build configuration for your generator. `BUILD_EXAMPLES` defaults to `ON`.
- Build the affected targets. For framework changes, build `GameFramework_Tests` and run the executable from the selected build configuration. The current framework `add_test` references the `GameFramework` library target, so direct execution is needed to validate the Catch2 suite.
- For rendering or integration changes, install the build to stage plugin binaries and assets. On Windows, run from the installed `Bin` directory, for example `.\Launcher.exe .\Examples\Hello3D .\GlfwWindowPlugin .\RenderPlugin_RHI`. Use `SimpleGame` for a 2D smoke test. These checks require a working window system, a compatible graphics driver, and the shader compiler used by the selected renderer. Enable graphics validation where available and investigate new validation messages.
- Report which checks ran and any missing prerequisites. Documentation-only changes can be checked against the source and build configuration.
