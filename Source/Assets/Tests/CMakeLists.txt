set(test_target Assets_Tests)
find_package(Catch2 CONFIG REQUIRED)

add_executable(${test_target}
  Test_GLSLShader.cpp
  Test_GLSLShaderCache.cpp
  Test_Material.cpp
  Test_MaterialCache.cpp
)
target_link_libraries(${test_target} PRIVATE Assets GameFramework Catch2::Catch2WithMain)
target_compile_definitions(${test_target} PRIVATE
  ASSETS_TEST_DIRECTORY="${CMAKE_CURRENT_BINARY_DIR}/fixtures/$<CONFIG>"
)

add_test(NAME ${test_target} COMMAND ${test_target})
if(WIN32)
  set_tests_properties(${test_target} PROPERTIES
    ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Assets>;PATH=path_list_prepend:$<TARGET_FILE_DIR:GameFramework>"
  )
endif()
