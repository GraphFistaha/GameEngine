set(this_target "Assets")

add_library(${this_target} SHARED
  Assets_def.h
  Assets.hpp
  CacheRegistration.hpp
  CacheRegistration.cpp
  Shaders/GLSLShader.hpp
  Shaders/GLSLShader.cpp
  Shaders/GLSLShaderCache.hpp
  Shaders/GLSLShaderCache.cpp
  Materials/Material.hpp
  Materials/MaterialCache.hpp
)

target_compile_definitions(${this_target} PRIVATE ASSETS_BUILD)
if(WIN32)
  target_compile_definitions(${this_target} PUBLIC ASSETS_DECLSPEC)
endif()

target_include_directories(${this_target}
  PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(${this_target} PRIVATE GameFramework)

if(BUILD_TESTING)
  add_subdirectory(Tests)
endif()

install(TARGETS ${this_target}
  RUNTIME DESTINATION Bin
  LIBRARY DESTINATION Lib
  ARCHIVE DESTINATION Lib
)
