project(RHI LANGUAGES C CXX)

set(BUILD_SHARED_LIBS OFF)
set(RHI_BUILD_SHARED OFF)
set(RHI_BUILD_TESTS OFF)
set(RHI_VULKAN_BACKEND ON)

# Use the parent toolchain and dependency graph when embedding RHI.
add_subdirectory(RHI/Source RHI)

# Static dependencies are linked into the shared RenderPlugin_RHI library.
if(TARGET vk-bootstrap)
    set_target_properties(vk-bootstrap PROPERTIES POSITION_INDEPENDENT_CODE ON)
endif()
