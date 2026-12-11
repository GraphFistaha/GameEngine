set(this_target "RenderPlugin_GL")

find_package(glad CONFIG REQUIRED)

add_library(${this_target} SHARED)

target_sources(${this_target} PRIVATE
  dllmain.cpp
  Program.hpp
  Program.cpp
  Render2D/BackgroundPipeline.hpp
  Render2D/BackgroundPipeline.cpp
  Render2D/Rect2DPipeline.hpp
  Render2D/Rect2DPipeline.cpp
  Render2D/Scene2D.hpp
  Render2D/Scene2D.cpp
  Render2D/Scene2DSubmission.hpp
  Render2D/Scene2DSubmission.cpp
  Render3D/CubePipeline.hpp
  Render3D/CubePipeline.cpp
  Render3D/Scene3D.hpp
  Render3D/Scene3D.cpp
  Render3D/Scene3DSubmission.hpp
  Render3D/Scene3DSubmission.cpp
  Textures/ArrayTexturePalette.hpp
  Textures/ArrayTexturePalette.cpp
  Textures/BindlessTexturePalette.hpp
  Textures/BindlessTexturePalette.cpp
  Textures/TexturePaletteGL.hpp
  Textures/TexturePaletteGL.cpp
  Textures/TextureAllocator.hpp
  Textures/TextureAllocator.cpp
  Textures/TextureUploadState.hpp
  Textures/TextureUploadState.cpp
  ScreenDevice.hpp
  ScreenDevice.cpp
)

target_include_directories(${this_target} PRIVATE "${SOURCE_DIR}")
target_link_libraries(${this_target} PRIVATE GameFramework Assets glad::glad)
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
