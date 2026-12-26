set(test_target RenderPlugin_GL_Tests)

find_package(Catch2 CONFIG REQUIRED)

add_executable(${test_target}
  Test_Programs.cpp
  ../Program.cpp
  ../Render3D/CubePipeline.cpp
)
target_include_directories(${test_target} PRIVATE ..)
target_compile_definitions(${test_target} PRIVATE
  OPENGL_TEST_SHADERS="${CMAKE_CURRENT_SOURCE_DIR}/../Assets/Shaders"
  NOMINMAX WIN32_LEAN_AND_MEAN
)
target_link_libraries(${test_target} PRIVATE GameFramework glad::glad Catch2::Catch2WithMain)

add_test(NAME ${test_target} COMMAND ${test_target})
if(WIN32)
  set_tests_properties(${test_target} PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:GameFramework>"
  )
endif()
