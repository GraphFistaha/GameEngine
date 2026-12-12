set(test_target ${this_target}_Tests)

add_executable(${test_target})
target_sources(${test_target}
PUBLIC
	"Test_StaticString.cpp"
	"Test_Storage.cpp"
	"Test_Files.cpp"
	"Test_Assets.cpp"
	"Test_ScopedCacheRegistration.cpp"
)

find_package(Catch2 REQUIRED)

target_link_libraries(${test_target}  PRIVATE
	Catch2::Catch2WithMain
	Assets
	GameFramework
)
add_test(NAME ${test_target} COMMAND ${test_target})

if(WIN32)
    set_tests_properties(${test_target} PROPERTIES
        ENVIRONMENT_MODIFICATION
          "PATH=path_list_prepend:$<TARGET_FILE_DIR:GameFramework>;PATH=path_list_prepend:$<TARGET_FILE_DIR:Assets>")
endif()
