set(this_target "RenderPlugin_GL")

find_package(glad CONFIG REQUIRED)
include(GenerateOpenGLAliases.cmake)
generate_opengl_aliases("${glad_INCLUDE_DIR}/glad/gl.h" "${CMAKE_CURRENT_BINARY_DIR}/generated")

add_library(${this_target} SHARED
  dllmain.cpp
  Shaders/BuiltinShaders.hpp
  OpenGL.h
  OpenGL.cpp
  Textures/Texture.cpp
  Textures/BindlessTexturePalette.cpp
  Textures/TextureCache.cpp
  DrawCallBuffer.cpp
  DrawCallBuffer.hpp
  DrawCall.hpp
  GeometryCache.hpp
  MaterialGroup.hpp
  MaterialGroup.cpp
  Shaders/GLSLShader.hpp
  Shaders/GLSLShader.cpp
  Shaders/Program.h
  Shaders/Program.cpp
  Shaders/ShaderPreprocessor.cpp
  Shaders/ShaderPreprocessor.hpp
  Render2D/BackgroundPipeline.hpp
  Render2D/BackgroundPipeline.cpp
  Render2D/Rect2DPipeline.hpp
  Render2D/Rect2DPipeline.cpp
  Render2D/Scene2D.hpp
  Render2D/Scene2D.cpp
  Render2D/Scene2DSubmission.hpp
  Render2D/Scene2DSubmission.cpp
  Render3D/CubeGeometryCache/CubeGeometryCache.hpp
  Render3D/CubeGeometryCache/CubeGeometryCache.cpp
  Render3D/CubePipeline.hpp
  Render3D/CubePipeline.cpp
  Render3D/Scene3D.hpp
  Render3D/Scene3D.cpp
  Render3D/Scene3DSubmission.hpp
  Render3D/Scene3DSubmission.cpp
  ScreenDevice.hpp
  ScreenDevice.cpp
)

target_link_libraries(${this_target} PRIVATE GameFramework glad::glad)
target_include_directories(${this_target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated")

TARGET_ASSETS_DIRECTORY(
  TARGET ${this_target}
  DIRECTORY "Assets"
  RESULT_DIRECTORY "Bin/RenderPluginGLData"
)

install(TARGETS ${this_target}
  RUNTIME DESTINATION Bin
  LIBRARY DESTINATION Lib
  ARCHIVE DESTINATION Lib
)

if(BUILD_TESTING)
  add_subdirectory(Tests)
endif()
