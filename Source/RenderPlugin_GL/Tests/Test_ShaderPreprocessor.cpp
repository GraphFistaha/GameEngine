//=========================================
/// \file Test_ShaderPreprocessor.cpp
/// \brief Checks GL shader assembly without a graphics context.
//=========================================
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#include <catch2/catch_test_macros.hpp>
#include <Files/FileManager.hpp>
#include <Shaders/ShaderPreprocessor.hpp>

using RenderPluginGL::PreprocessShader;

//--------------------------------------------
//
// Define injection preserves directives and comments.
//
// 1. Pass a commented source with CRLF and verify byte-for-byte preservation.
// 2. Add two names and a duplicate after the version and verify line restoration.
// 3. Check a versionless shader and reject malformed names.
//
//--------------------------------------------
TEST_CASE("GLSL defines belong to a single stage", "[ShaderPreprocessor]")
{
  const std::string source = "/*\n#include <missing>\n*/ #version 430 core\r\n"
                             "// #include <missing>\n#ifdef A\n#endif";
  CHECK(PreprocessShader("stage.vert", source) == source);
  CHECK(PreprocessShader("stage.vert", source, {"A", "_B2", "A"}) ==
        "/*\n#include <missing>\n*/ #version 430 core\r\n#define A\n#define _B2\n#line 4\n"
        "// #include <missing>\n#ifdef A\n#endif");
  CHECK(PreprocessShader("stage.vert", "void main() {}", {"A"}) ==
        "#define A\n#line 1\nvoid main() {}");
  CHECK(PreprocessShader("stage.vert", "#version 430 /* note\n*/\n", {"A"})
          .starts_with("#version 430\n#define A\n#line 1\n /* note"));
  for (const std::string_view name : {"", "1A", "A B", "A=1", "A\n#error"})
  {
    CHECK(PreprocessShader("stage.vert", source, {name}).empty());
  }
}

//--------------------------------------------
//
// VFS includes expand once per normalized path.
//
// 1. Mount two branches sharing a BOM-prefixed leaf with a cycle back to the root.
// 2. Expand both branches inside conditional text and repeat the first branch.
// 3. Verify exact order, file IDs, line restoration and a fresh set on the next call.
//
//--------------------------------------------
TEST_CASE("GLSL expansion follows virtual paths and leaves conditionals to GL",
          "[ShaderPreprocessor]")
{
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "Includes";
  std::filesystem::create_directories(root);
  std::ofstream(root / "a", std::ios::binary) << "#include <Inc/./leaf>\nA";
  std::ofstream(root / "b", std::ios::binary) << "#include <Inc/sub/../leaf>\nB";
  std::ofstream(root / "leaf", std::ios::binary) << "\xEF\xBB\xBF#include <Other/root.vert>\nLEAF";
  GameFramework::GetFileManager().Mount("Inc", GameFramework::CreateDirectoryMountPoint(root));
  const std::string source =
    "#if 0\n# include <Inc/a> // first\n#include <Inc/b>\n#endif\n#include <Inc/a>\n";
  const std::string expected = "#if 0\n#line 1 1\n#line 1 2\n\nLEAF\n#line 1 1\n\nA\n"
                               "#line 2 0\n // first\n#line 1 3\n\nB\n#line 3 0\n\n#endif\n\n";
  CHECK(PreprocessShader("Other/root.vert", source) == expected);
  CHECK(PreprocessShader("Other/root.vert", source) == expected);
}

//--------------------------------------------
//
// Include failures discard all partial output.
//
// 1. Mount versioned, empty and binary files.
// 2. Request invalid files and malformed directives after valid text.
// 3. Expect the empty failure result for each input.
//
//--------------------------------------------
TEST_CASE("GLSL include errors discard partial output", "[ShaderPreprocessor]")
{
  const std::filesystem::path root = std::filesystem::path(OPENGL_TEST_MATERIALS) / "BadIncludes";
  std::filesystem::create_directories(root);
  std::ofstream(root / "version") << "#version 430";
  std::ofstream(root / "empty") << "";
  std::ofstream(root / "binary") << "ABC" << '\0';
  GameFramework::GetFileManager().Mount("Bad", GameFramework::CreateDirectoryMountPoint(root));
  for (const std::string_view arg :
       {"<Bad/version>", "<Bad/empty>", "<Bad/binary>", "<Bad/missing>", "\"quoted\"", "<>",
        "<Bad/version", "<Bad/version> extra", ""})
  {
    CAPTURE(arg);
    CHECK(PreprocessShader("root.frag", "#version 430\n#include " + std::string(arg)).empty());
  }
}
