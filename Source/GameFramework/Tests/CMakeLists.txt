set(test_target ${this_target}_Tests)

add_executable(${test_target})
target_sources(${test_target}
PUBLIC
	"Test_StaticString.cpp"
	"Test_Storage.cpp"
	"Test_Files.cpp"
	"Test_StringId.cpp"
	"Test_Assets.cpp"
	"Test_Material.cpp"
	"Test_MaterialCache.cpp"
	"Textures/Test_Image.cpp"
	"Textures/Test_TextureSlot.cpp"
)

target_compile_definitions(${test_target} PRIVATE
  ASSETS_TEST_DIRECTORY="${CMAKE_CURRENT_BINARY_DIR}/fixtures/$<CONFIG>"
)

find_package(Catch2 REQUIRED)

target_link_libraries(${test_target}  PRIVATE
	Catch2::Catch2WithMain
	GameFramework
)
add_test(NAME ${test_target} COMMAND ${test_target})

if(WIN32)
    set_tests_properties(${test_target} PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:GameFramework>")
endif()
