set(test_target RenderPlugin_GL_Tests)

find_package(Catch2 CONFIG REQUIRED)

add_executable(${test_target}
  Test_GLSLShader.cpp
  Test_Contexts.cpp
  Textures/Test_MaterialDraw.cpp
  Textures/Test_Texture.cpp
  Textures/Test_TextureCache.cpp
  Test_Programs.cpp
  Test_ShaderPreprocessor.cpp
  TestWindow.hpp
  Test_MaterialGroup.cpp
  Test_CubeGeometryCache.cpp
  Test_DrawCallBuffer.cpp
  ../MaterialGroup.cpp
  ../DrawCallBuffer.cpp
  ../Render3D/CubeGeometryCache/CubeGeometryCache.cpp
  ../OpenGL.cpp
  ../Textures/Texture.cpp
  ../Textures/BindlessTexturePalette.cpp
  ../Textures/TextureCache.cpp
  ../Shaders/GLSLShader.cpp
  ../Shaders/Program.cpp
  ../Shaders/ShaderPreprocessor.cpp
  ../Render3D/CubePipeline.cpp
  ../Render3D/Scene3D.cpp
  ../Render3D/Scene3DSubmission.cpp
)
target_include_directories(${test_target} PRIVATE .. ${CMAKE_CURRENT_BINARY_DIR}/../generated)
target_compile_definitions(${test_target} PRIVATE
  WINDOW_PLUGIN_PATH="$<TARGET_FILE_DIR:GlfwWindowPlugin>/GlfwWindowPlugin"
  OPENGL_TEST_SHADERS="${CMAKE_CURRENT_SOURCE_DIR}/../Assets/Shaders"
  OPENGL_TEST_MATERIALS="${CMAKE_CURRENT_BINARY_DIR}/fixtures/$<CONFIG>"
  NOMINMAX WIN32_LEAN_AND_MEAN
)
add_dependencies(${test_target} GlfwWindowPlugin)
target_link_libraries(${test_target} PRIVATE GameFramework glad::glad Catch2::Catch2WithMain)

add_test(NAME ${test_target} COMMAND ${test_target} "~[GLSLReader]")
add_test(NAME GLSLReader_Tests COMMAND ${test_target} "[GLSLReader]")
set_tests_properties(${test_target} PROPERTIES LABELS "graphics")
if(WIN32)
  set_tests_properties(${test_target} GLSLReader_Tests PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:GameFramework>"
  )
endif()
