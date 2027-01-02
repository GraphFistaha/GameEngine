//=========================================
/// \file Test_DrawCallBuffer.cpp
/// \brief Checks the actual packed SSBO and indirect data using OpenGL readback.
//=========================================
#include <array>
#include <cstdint>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <DrawCallBuffer.hpp>
#include <OpenGL.h>

#include "TestWindow.hpp"

using namespace GameFramework;
using namespace RenderPluginGL;

//--------------------------------------------
//
// Packs commands and transforms, then grows and reuses GPU storage.
//
// 1. Submit an empty group, two translated instances and a third separate instance.
// 2. Read back the three instance records and both commands. Check offsets and geometry fields.
// 3. Clear and upload 10,000 transforms. Verify the last one and record buffer sizes.
// 4. Clear and upload a single cube. Expect reset indices and unchanged GPU capacity.
// 5. Release the buffer and verify that both GL names are retired.
//
//--------------------------------------------
TEST_CASE("Indirect commands address contiguous object data across frames",
          "[OpenGL][DrawCallBuffer]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  GLint objects = 0;
  GLint indirect = 0;
  {
    DrawCallBuffer buffer;
    const MultiDrawElementsCommand geometry{36, 90, 2, -1, 45};
    std::array<Mat4f, 3> matrices;
    matrices[0].m[12] = 4;
    matrices[1].m[12] = 7;
    matrices[2].m[12] = 9;
    CHECK(buffer.AddDrawCall(geometry, {}) == UINT32_MAX);
    const MaterialData material{{1, 2}, {3, 4}};
    CHECK(buffer.AddDrawCall(geometry, std::span(matrices).first(2), material) == 0);
    CHECK(buffer.AddDrawCall({6, 0, 0, 0, 0}, std::span(matrices).last(1)) == 1);
    REQUIRE(buffer.Upload());
    buffer.Bind();
    glGetIntegeri_v(GL_SHADER_STORAGE_BUFFER_BINDING, 0, &objects);
    glGetIntegerv(GL_DRAW_INDIRECT_BUFFER_BINDING, &indirect);
    REQUIRE(objects != 0);
    REQUIRE(indirect != 0);
    REQUIRE(objects != indirect);

    std::array<MultiDrawElementsCommand, 2> commands{};
    glGetBufferSubData(GL_DRAW_INDIRECT_BUFFER, 0, sizeof(commands), commands.data());
    CHECK(commands[0].count == 36);
    CHECK(commands[0].instanceCount == 2);
    CHECK(commands[0].firstIndex == 2);
    CHECK(commands[0].baseVertex == -1);
    CHECK(commands[0].baseInstance == 0);
    CHECK(commands[1].count == 6);
    CHECK(commands[1].instanceCount == 1);
    CHECK(commands[1].baseInstance == 2);
    std::array<InstanceData, 3> uploaded;
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof(uploaded), uploaded.data());
    for (size_t i = 0; i < matrices.size(); ++i)
    {
      CHECK(uploaded[i].material == (i < 2 ? material : MaterialData{}));
      CHECK(uploaded[i].transform.m[12] == matrices[i].m[12]);
    }

    buffer.Clear();
    std::vector<Mat4f> large(10'000);
    large.back().m[12] = 42;
    CHECK(buffer.AddDrawCall(geometry, large) == 0);
    REQUIRE(buffer.Upload());
    buffer.Bind();
    InstanceData last;
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, (large.size() - 1) * sizeof(InstanceData), sizeof(InstanceData),
                       &last);
    CHECK(last.transform.m[12] == 42);
    GLint capacity = 0;
    glGetBufferParameteriv(GL_SHADER_STORAGE_BUFFER, GL_BUFFER_SIZE, &capacity);
    CHECK(capacity >= large.size() * sizeof(InstanceData));

    buffer.Clear();
    CHECK(buffer.AddDrawCall(geometry, std::span(matrices).last(1)) == 0);
    REQUIRE(buffer.Upload());
    buffer.Bind();
    GLint current = 0;
    glGetBufferParameteriv(GL_SHADER_STORAGE_BUFFER, GL_BUFFER_SIZE, &current);
    CHECK(current == capacity);
    glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof(InstanceData), &last);
    CHECK(last.transform.m[12] == 9);
    glGetBufferSubData(GL_DRAW_INDIRECT_BUFFER, 0, sizeof(MultiDrawElementsCommand),
                       commands.data());
    CHECK(commands[0].baseInstance == 0);
    CHECK(commands[0].instanceCount == 1);
  }
  CHECK_FALSE(glIsBuffer(objects));
  CHECK_FALSE(glIsBuffer(indirect));
  CHECK(glGetError() == GL_NO_ERROR);
}

//--------------------------------------------
//
// Recovers from rejected submissions and allocation failure.
//
// 1. Limit the context to two object records and upload an empty frame.
// 2. Reject a three-object group, then accept two objects at command zero.
// 3. Simulate a failed GPU allocation, restore the allocator and retry successfully.
//
//--------------------------------------------
TEST_CASE("Draw buffer rejects excessive groups and reports failed uploads",
          "[OpenGL][DrawCallBuffer]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  glGetInteger64v = [](GLenum name, GLint64 * value)
  {
    CHECK(name == GL_MAX_SHADER_STORAGE_BLOCK_SIZE);
    *value = 2 * sizeof(InstanceData);
  };
  DrawCallBuffer buffer;
  CHECK(buffer.Upload());
  const MultiDrawElementsCommand geometry{36, 0, 0, 0, 0};
  const std::array<Mat4f, 3> matrices{};
  CHECK(buffer.AddDrawCall(geometry, matrices) == UINT32_MAX);
  CHECK(buffer.AddDrawCall(geometry, std::span(matrices).first(2)) == 0);

  const PFNGLBUFFERDATAPROC allocate = glBufferData;
  glBufferData = [](GLenum, GLsizeiptr, const void *, GLenum) {};
  CHECK_FALSE(buffer.Upload());
  glBufferData = allocate;
  REQUIRE(buffer.Upload());
  buffer.Bind();
  MultiDrawElementsCommand command{};
  glGetBufferSubData(GL_DRAW_INDIRECT_BUFFER, 0, sizeof(command), &command);
  CHECK(command.baseInstance == 0);
  CHECK(command.instanceCount == 2);
  CHECK(glGetError() == GL_NO_ERROR);
}
