//=========================================
/// \file Test_CubeGeometryCache.cpp
/// \brief Verifies persistent cube geometry and per-frame transformation groups.
//=========================================
#include <catch2/catch_test_macros.hpp>
#include <OpenGL.h>
#include <Render/Primitive3d/Cube.hpp>
#include <Render3D/CubeGeometryCache/CubeGeometryCache.hpp>

#include "TestWindow.hpp"

using namespace GameFramework;
using namespace RenderPluginGL;

//--------------------------------------------
//
// Groups interleaved cubes without changing the persistent indexed geometry.
//
// 1. Bind a new cache. Verify its position attribute and 36 unsigned indices.
// 2. Push translated cubes into groups 3 and 900. Check order and an absent group.
// 3. Clear, reuse group 3, and expect only the new transform and the original VAO.
// 4. Destroy the cache and check that all three GL objects are released.
//
//--------------------------------------------
TEST_CASE("Cube geometry persists across frame resets and groups stay independent",
          "[OpenGL][Geometry]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  GLint vao = 0;
  GLint vertexBuffer = 0;
  GLint indexBuffer = 0;
  {
    CubeGeometryCache cache;
    cache.Bind();
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &indexBuffer);
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &vertexBuffer);
    REQUIRE(vao != 0);
    REQUIRE(vertexBuffer != 0);
    REQUIRE(indexBuffer != 0);
    GLint size = 0;
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &size);
    CHECK(size == GL_TRUE);
    glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_SIZE, &size);
    CHECK(size == 3);
    glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
    CHECK(size == 36 * sizeof(GLuint));

    cache.Push(3, Render::Cube({1, 0, 0}, {}));
    cache.Push(900, Render::Cube({2, 0, 0}, {}));
    cache.Push(3, Render::Cube({3, 0, 0}, {}));
    const DrawCall group = cache.GetDrawCommand(3);
    CHECK(group.command.count == 36);
    CHECK(group.command.firstIndex == 0);
    CHECK(group.command.baseVertex == 0);
    REQUIRE(group.transforms.size() == 2);
    CHECK(group.transforms[0].m[12] == 1);
    CHECK(group.transforms[1].m[12] == 3);
    REQUIRE(cache.GetDrawCommand(900).transforms.size() == 1);
    CHECK(cache.GetDrawCommand(900).transforms[0].m[12] == 2);
    CHECK(cache.GetDrawCommand(4).transforms.empty());

    cache.Clear();
    CHECK(cache.GetDrawCommand(3).transforms.empty());
    CHECK(cache.GetDrawCommand(900).transforms.empty());
    cache.Push(3, Render::Cube());
    REQUIRE(cache.GetDrawCommand(3).transforms.size() == 1);
    CHECK(cache.GetDrawCommand(3).transforms[0].m[12] == 0);
    cache.Bind();
    GLint current = 0;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &current);
    CHECK(current == vao);
  }
  CHECK_FALSE(glIsVertexArray(vao));
  CHECK_FALSE(glIsBuffer(vertexBuffer));
  CHECK_FALSE(glIsBuffer(indexBuffer));
  CHECK(glGetError() == GL_NO_ERROR);
}

//--------------------------------------------
//
// Failed geometry storage leaves no drawable cubes or stale resource names.
//
// 1. Suppress storage allocation while allowing the real VAO and buffers to be acquired.
// 2. Construct the cache and verify the failed geometry is unbound and released.
// 3. Push one cube and expect an empty group.
// 4. Trap deletion calls during destruction and verify no name is deleted twice.
//
//--------------------------------------------
TEST_CASE("Failed cube storage releases partial geometry exactly once", "[OpenGL][Geometry]")
{
  const std::unique_ptr<IPluginLoader> loader = LoadPlugin(WINDOW_PLUGIN_PATH);
  const WindowUPtr window = Tests::CreateTestWindow(*loader);
  OpenGL active(dynamic_cast<IOpenGLContext &>(*window));
  glBufferData = [](GLenum, GLsizeiptr, const void *, GLenum) {};
  {
    CubeGeometryCache cache;
    GLint vao = -1;
    GLint vertices = -1;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &vao);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &vertices);
    CHECK(vao == 0);
    CHECK(vertices == 0);
    cache.Push(1, Render::Cube());
    CHECK(cache.GetDrawCommand(1).transforms.empty());
    glDeleteBuffers = [](GLsizei, const GLuint *)
    {
      FAIL_CHECK("Deleted a buffer again after allocation failure");
    };
    glDeleteVertexArrays = [](GLsizei, const GLuint *)
    {
      FAIL_CHECK("Deleted a vertex array again after allocation failure");
    };
  }
  CHECK(glGetError() == GL_NO_ERROR);
}
