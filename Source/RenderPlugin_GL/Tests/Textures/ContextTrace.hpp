//=========================================
/// \file ContextTrace.hpp
/// \brief Context-local trace storage for GL callbacks without a user pointer.
//=========================================
#pragma once

#include <memory>
#include <tuple>

#include <catch2/catch_test_macros.hpp>
#include <OpenGL.h>

namespace RenderPluginGL::Tests
{
//--------------------------------------------
//
// Preserve and forward the original debug callback until the local trace leaves scope.
//
//--------------------------------------------
template<typename Trace>
auto AttachTrace(Trace & trace)
{
  REQUIRE(glDebugMessageCallback != nullptr);
  REQUIRE(glGetPointerv != nullptr);
  void * callback = nullptr;
  void * parameter = nullptr;
  glGetPointerv(GL_DEBUG_CALLBACK_FUNCTION, &callback);
  glGetPointerv(GL_DEBUG_CALLBACK_USER_PARAM, &parameter);
  using State = std::tuple<Trace *, GLDEBUGPROC, void *>;
  const GLboolean synchronous = glIsEnabled(GL_DEBUG_OUTPUT_SYNCHRONOUS);
  const auto restore = [synchronous](State * state)
  {
    glDebugMessageCallback(std::get<1>(*state), std::get<2>(*state));
    if (!synchronous)
    {
      glDisable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    }
    delete state;
  };
  std::unique_ptr<State, decltype(restore)> state(new State(&trace,
                                                            reinterpret_cast<GLDEBUGPROC>(callback),
                                                            parameter),
                                                  restore);
  // The driver must finish forwarding each message before the trace can leave scope.
  glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
  glDebugMessageCallback(
    [](GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei length,
       const GLchar * message, const void * user)
    {
      const auto & [data, original, param] = *static_cast<const State *>(user);
      if (original)
      {
        original(source, type, id, severity, length, message, param);
      }
    },
    state.get());
  return state;
}

//--------------------------------------------
//
// Read the current context's trace from a test callback.
//
//--------------------------------------------
template<typename Trace>
Trace & ActiveTrace()
{
  void * parameter = nullptr;
  glGetPointerv(GL_DEBUG_CALLBACK_USER_PARAM, &parameter);
  using State = std::tuple<Trace *, GLDEBUGPROC, void *>;
  return *std::get<0>(*static_cast<State *>(parameter));
}
} // namespace RenderPluginGL::Tests
