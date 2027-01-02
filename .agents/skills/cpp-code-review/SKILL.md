---
name: cpp-code-review
description: Review C++ diffs and self-review C++ changes in GameEngine. Check naming, explicit types, formatting, comments, ownership, exception safety, header dependencies, and unit-test coverage.
---

# C++ code review

Read the applicable repository instructions and the complete in-scope diff, including new files. For a branch or commit review, use the requested base. Read the relevant callers, contracts, and tests. Trace changed behavior through its normal entry point and check the failure paths that can affect callers. In GameEngine, check module ownership and consult `AGENTS.md` before proposing a public framework API or plugin ABI change.

## GameEngine organization and validation

- Never use operating-system preprocessor conditions in project C++ code. Reject `#ifdef _WIN32`, `#if defined(__linux__)`, `__APPLE__`, and equivalent tests. Use portable interfaces or let CMake select platform-specific translation units.
- Never condition project C++ code on `NDEBUG`, including `#ifndef NDEBUG` and equivalent expressions. Use runtime capabilities or explicit configuration for optional behavior.
- Flag duplicated configuration values. Keep each requirement in its existing configuration object and check operation results at the point of use.

- Identify affected modules and contracts first. Keep changes in the responsible module, reuse framework services, and keep functions focused. Name constants that carry domain meaning and limit formatting changes to edited code.
- Use C++20, the `GameFramework` namespace for framework code, and existing plugin namespaces for plugin implementations. Use `.hpp` with `#pragma once` and place translation-unit helpers in anonymous namespaces. Save project source and documentation as UTF-8 with BOM.
- Give classes with out-of-line methods matching, class-named `.hpp` and `.cpp` files, including substantial adapters and submission classes. Keep small implementation-only helpers in their consuming `.cpp`. Group related files by responsibility and use `Render2D/` and `Render3D/` for the corresponding scenes, submissions, and concrete pipelines.
- Prefer composition for shared behavior. Introduce a base class when callers need a shared interface or polymorphic behavior. Keep ownership visible in the resource owner and extract helpers with a clear responsibility.
- When changing a multi-context graphics loader, inspect how the pinned version stores its procedure resolver and reuses context slots. Test first use after switching windows and new context registration after out-of-order teardown.
- For rendering changes, check frame and resize behavior, GPU completion, transfer visibility, host synchronization, and performance. Use the renderer's resource cleanup and transfer mechanisms and the narrowest sufficient synchronization. State required GPU capabilities and how unsupported configurations are handled. For shared assets, check which callers may wait and whether the readiness contract allows blocking.
- When architecture, workflows, or design decisions change, update Markdown in the relevant subsystem under `Docs/`, such as `Docs/Render/`. Explain component relationships, decisions, verification steps, and known limits. Keep links current when files move or are replaced, distinguish implemented behavior from deferred work, and record the checks actually run.
- Before presenting a third-party migration plan, show the exact consumer include, call syntax, and location of any namespace directives. Trace the dependency through shared headers and identify compatibility steps that let each migration commit build within the repository file limit. Validate each staged change before proceeding.
- Split larger changes into independently reviewable parts and, when committing is in scope, small independently buildable commits. Keep source moves and formatting focused so reviewers can follow behavior changes.


## Names and types

- Name variables for their role and distinguish values with different units or meanings, such as `frameIndex` and `frameCount`. Use established domain abbreviations and keep short loop indices local to simple loops.
- Follow `.clang-tidy` for naming. In GameEngine, use lower camel case for variables and parameters, `m_` for private and protected data members, and upper camel case for class names, aliases, and type template parameters.
- Prefer explicit types at declarations, including local variables and loop elements. Make width, signedness, ownership, and borrowing visible when they matter. Check arithmetic and conversions at indexing, serialization, and library boundaries.
- Allow `auto` when the initializer already states the type or when spelling it is impractical, as with lambda types or some generic code. Spell out `const`, `&`, and `*` where applicable. Check that placeholder deduction preserves the intended copy, borrow, or mutation.
- Prefer `const` for locals that stay fixed and for member functions that preserve logical state. Mark converting constructors `explicit` unless implicit conversion is part of the intended API.

## Formatting and declarations

- Apply the repository's `.clang-format` to edited C++ lines. In GameEngine, use two-space indentation and put opening braces on their own line for functions, classes, structs, and control statements.
- Brace every `if`, `else if`, `else`, `for`, `while`, and `do` body, including single statements. Put `else` and `else if` on their own lines. Prefer a range-based loop when visiting elements directly. Use an indexed loop when position is part of the logic.
- Minimize return statements. Prefer a single return per function when the result can be computed without awkward nesting or extra state. During review, look for branches that return the same result and bring them together at one exit where practical.
- Use `class` for types that enforce invariants through a public interface. Use `struct` for simple records or interfaces whose members are public by design. Keep access sections aligned with the declaration and indent their contents. Mark a class or struct `final` when its design rules out inheritance. Check existing extension points and downstream users before adding `final` to an existing type.
- Spell every overriding declaration with both `virtual` and `override`, including an overriding destructor. Use `virtual` on the original declaration and keep a virtual destructor on bases whose objects can be destroyed polymorphically.
- Put `template<typename Element>` on a separate line above the declaration. Give type parameters names that describe their role and use C++20 constraints when the interface requires particular operations or properties.

```cpp
/// Stores the number of frames processed.
struct FrameStats final
{
  int frameCount = 0;
};

/// Updates the statistics for submitted frames.
class FrameCounter final : public IFrameCounter
{
public:
  /// Records one frame without allocating.
  virtual void RecordFrame() noexcept override;

private:
  FrameStats m_stats;
};

/// Records each ready frame in the supplied counter.
template<typename Frame>
void RecordReadyFrames(const std::vector<Frame> & frames, IFrameCounter & counter)
{
  for (const Frame & frame : frames)
  {
    if (frame.IsReady())
    {
      counter.RecordFrame();
    }
  }
}
```

## Comments

- Use English Doxygen `/// brief description` at each class, struct, and method declaration, including private methods, constructors, destructors, and operators. If there is no separate declaration, document the definition. Use Doxygen tags such as `\param`, `\return`, and `\note` when they clarify the contract. Keep the comment in one place. Document a contract when the caller must know about ownership, validity, ordering, thread or context restrictions, or failure.
- Use `//` for implementation notes. Explain the invariant, ordering, or reason the code depends on. Remove stale comments and comments that repeat the statement below them.
- Place a comment header immediately above each function implementation. Use a brief English description of what the function does and match this format.

```cpp
//--------------------------------------------
//
// brief description
//
//--------------------------------------------
```

- If function call contains bool argument, comment it with name with argument like this `someFunc(true /*<name of argument>*/)`
- In the beginning of each file there must be a Banner comment contains info about name of file and file description.
```cpp
//=========================================
/// \file    math_utils.h
/// \brief   Declarations for basic mathematical helper functions.
///
/// This header provides simple utilities for common arithmetic operations
/// that are used across multiple modules.
///
/// \author  Jane Doe
//=========================================
```

There is some examples of comments
```cpp

/// The description of struct/class
/// \note - write here some note, not obvious info, important details about usage
struct SomeStruct
{

private:
  int m_val; ///< Description of member
};

/// Description of func
/// \param a - description of parameter
/// \return description of return value
/// \note - write here some note, not obvious info, important details about usage
int MyFunc(A a)
{

}

```

### Test scenario banners

Place a scenario banner immediately above every new or modified unit, integration, or smoke test case. Give it a short English title and number the steps in execution order. Describe the concrete inputs, actions, and expected results. Use the separator style below for C++ tests. For smoke scripts, use the same structure with the script's comment syntax.

```cpp
//--------------------------------------------
//
// Reads a file from a mounted directory.
//
// 1. Create a file containing known bytes.
// 2. Mount the directory containing the file.
// 3. Open and read the file through the file manager.
// 4. Expect the returned bytes to match the original contents.
//
//--------------------------------------------
TEST_CASE("Read a file from a mounted directory", "[Files]")
```

## Ownership and RAII

- Never introduce two-phase initialization or manual teardown. Reject `Init`, `Initialize`, `Destroy`, `Shutdown`, `Deinitialize` and equivalent lifecycle methods, including private helpers or free functions that recreate the same protocol. Constructors must establish a usable object and destructors must release its resources. For deferred work, defer construction. For recoverable failures, use a factory that returns a complete object or an explicit failure. Flag readiness checks and flags that compensate for incomplete construction.
- Never declare a variable with static storage duration without explicit user approval. Flag such declarations during review even when the `static` keyword is absent. This includes global and anonymous-namespace variables, function-local statics, static data members, and any `const` or `constexpr` variables with static storage duration.
- Prefer instance members or automatic local variables with clear ownership. When requesting approval for static storage, explain why it is necessary, which alternatives you considered, and how initialization, lifetime, cleanup, and thread safety are managed.
- Acquire resources into RAII owners and release them through destruction. Check early returns, partial construction, moves, and exception unwinding so that every acquired resource is released exactly once. Automatic cleanup matters for memory, locks, files, library handles, and GPU resources.
- Prefer value members and existing RAII wrappers. Use `std::unique_ptr` for single ownership and `std::shared_ptr` only for an actual shared lifetime. Prefer the Rule of Zero. For a custom resource owner, verify copy and move semantics and destruction order. Check that plugin-created objects are destroyed before their libraries unload and that GPU resources remain alive until their last use completes.
- Keep references scoped to parameters or local variables by default. Flag new or newly proposed reference data members, including reference members hidden behind aliases. Ask the user for permission before accepting or implementing an exception. Explain why value ownership or a short-lived borrow is unsuitable and how the referent is guaranteed to outlive the holder through construction, use, moves, and destruction.
- Check stored pointers, `std::reference_wrapper`, views, and escaping lambda captures for the same lifetime hazards. Use them only when their semantics fit and the lifetime is established. Check invalidation through container edits, queued work, and teardown.

## Thread safety

Before adding synchronization, obtain explicit user approval. This includes mutexes, atomics, once flags, condition variables, and other synchronization mechanisms.
In the approval request, identify the shared state and the concurrent accesses that can race. Explain why existing thread ownership or ordering is insufficient, and describe the proposed mechanism, where it will be used, what it protects, and which callers may block.

## Exception guarantees

Reserve exceptions for exceptional failures. Use the existing result or status contract for expected failures.
Before adding an explicit `throw`, explain why the failure is exceptional and where it will be handled, then obtain explicit user approval.
Do not add `try` or `catch` blocks. Let exceptions propagate to the existing handler higher in the call stack. Use RAII to preserve cleanup and invariants during unwinding.

- **No-throw guarantee.** No exception escapes. Prefer `noexcept` where this holds for all supported inputs, especially for destructors, cleanup, swap, and move operations. Check every potentially throwing call, allocation, copy, and return-value construction. An escaping exception from a `noexcept` function terminates the process. Use conditional `noexcept` when the guarantee depends on a template argument.
- **Strong guarantee.** Prefer this for operations that can throw and modify state. If an exception occurs, the operation leaves the observable state covered by its contract unchanged. Stage potentially throwing work in RAII-managed temporaries, then commit with a non-throwing operation. Check partial updates across objects and visible side effects when they are part of the contract.
- **Basic guarantee.** When a strong guarantee is impractical, preserve invariants, release resources, and document what state may have changed and how callers can continue. Flag paths that can leak, corrupt invariants, or invalidate the documented guarantee.

## Headers and library boundaries

- Use angle brackets for includes, including project headers. Use paths relative to a configured include directory, for example `#include <Assets/Assets_def.h>`. If you include .hpp for .cpp with same name - use quote include, f.e `#include "Class.hpp"`
- Define shared-library import and export macros in a checked-in `<moduleName>_def.h` header. Select platform-specific visibility definitions through the build system. Keep the module build macro private to its CMake target. Do not use CMake's `generate_export_header`.
- Keep ordinary function bodies in `.cpp` files, including simple accessors. Avoid writing `inline` definitions or in-class bodies for ordinary functions. Keep declarations in the matching `.hpp`. Allow header definitions when callers need them for open-ended template instantiation or constant evaluation. Move template-independent work to `.cpp` and consider explicit instantiation when the supported types are intentionally fixed.
- Keep headers self-contained and include the standard headers needed by their declarations. Prefer moving implementation-only standard and third-party includes to `.cpp`. Forward-declare project types where incomplete types suffice. Use vendor-provided forward declarations when available and avoid declaring standard library types yourself.
- For wide file streams, test EOF queries followed by a relative seek on the target standard library. On MSVC, peeking a wide character can buffer it and change the position used by a subsequent seek.
- When a synchronous decoder accepts an opaque callback pointer, pass the existing virtual file reader directly while its owner stays in scope. Add a wrapper only when the callback contract requires extra state. Check relative seek and EOF in the concrete reader before adding cursor or size logic to the decoder.
- Isolate third-party calls, types, and macros in the owning module's implementation or a private adapter. Prefer project types at module boundaries. Where an opaque implementation owns an incomplete type, define its destruction and any other operations that require the complete type in the `.cpp`. Verify dependency visibility and preserve public API and ABI contracts.

## Unit-test coverage and findings

- Check every new or modified test case against [Test scenario banners](#test-scenario-banners). Flag missing, incomplete, or outdated banners.
- Create generated virtual-file fixtures before constructing their directory mount. The directory mount indexes the files it sees at construction, so remount after creating a file when a test needs it to appear later.
- Map each changed behavior to existing unit tests and their assertions. Check representative success paths, relevant boundaries, and reachable failures. For fixes, look for a regression test that fails before the fix and passes after it. For resource ownership or exception guarantees, look for tests that exercise partial failure and verify cleanup, rollback, or the documented post-failure state.
- Run the relevant tests where possible. For GameEngine framework changes, build `GameFramework_Tests` and run the Catch2 executable directly from the selected build configuration. Use the repository's integration checks when behavior crosses module or plugin boundaries.
- Use available line or branch coverage reports to locate gaps in changed code. Verify that tests assert the behavior in question. Report uncovered scenarios and their consequences, and state which checks ran and any gaps in verification.
- In review-only work, report actionable findings in severity order with file and line, a triggering scenario, and its impact. In self-review, fix in-scope issues and verify the resulting diff. Tie style and design findings to a concrete rule or maintenance cost.

[Background reading on C++ code review](https://github.com/awesome-skills/code-review-skill/blob/main/reference/cpp.md#const-correctness-and-api-design)
