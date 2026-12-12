find_package(stb CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_library(Assets SHARED)
target_sources(Assets PRIVATE
  MaterialAsset.hpp
  MaterialAsset.cpp
  MaterialAssetCache.hpp
  MaterialAssetCache.cpp
  ScopedCacheRegistration.hpp
  ScopedCacheRegistration.cpp
  TextureAsset.hpp
  TextureAsset.cpp
  TextureAssetCache.hpp
  TextureAssetCache.cpp
  StbImage.cpp
)
include(GenerateExportHeader)
generate_export_header(Assets)
target_include_directories(Assets PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(Assets PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN STBI_NO_STDIO)
target_link_libraries(Assets PUBLIC GameFramework PRIVATE stb::stb nlohmann_json::nlohmann_json)

if(BUILD_TESTING)
  add_subdirectory(Tests)
endif()

install(TARGETS Assets
  RUNTIME DESTINATION Bin
  LIBRARY DESTINATION Lib
  ARCHIVE DESTINATION Lib
)
