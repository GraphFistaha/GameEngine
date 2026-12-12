find_package(Catch2 REQUIRED)

add_executable(Assets_Tests Test_ScopedCacheRegistration.cpp)
target_link_libraries(Assets_Tests PRIVATE Assets Catch2::Catch2WithMain)
add_test(NAME Assets_Tests COMMAND Assets_Tests)

if(WIN32)
  set_tests_properties(Assets_Tests PROPERTIES ENVIRONMENT_MODIFICATION
    "PATH=path_list_prepend:$<TARGET_FILE_DIR:GameFramework>;PATH=path_list_prepend:$<TARGET_FILE_DIR:Assets>")
endif()
