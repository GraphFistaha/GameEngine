set(this_target "RenderPlugin_GL")

find_package(glad CONFIG REQUIRED)

add_library(${this_target} SHARED
  dllmain.cpp
  Program.hpp
  Program.cpp
  Pipeline.hpp
  Pipeline.cpp
  Scene2D.hpp
  Scene2D.cpp
  Scene3D.hpp
  Scene3D.cpp
  ScreenDevice.hpp
  ScreenDevice.cpp
)

target_link_libraries(${this_target} PRIVATE GameFramework glad::glad)
target_compile_definitions(${this_target} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)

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
