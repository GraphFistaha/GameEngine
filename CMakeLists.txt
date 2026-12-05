cmake_minimum_required(VERSION 3.25)
project(GameFramework LANGUAGES C CXX)

option(BUILD_EXAMPLES "Build example programs" ON)
include(CTest)

set(SOURCE_DIR "${PROJECT_SOURCE_DIR}/Source")
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
include("${SOURCE_DIR}/assets.cmake")

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${PROJECT_SOURCE_DIR}/Build/${CMAKE_BUILD_TYPE}" CACHE PATH "Installation directory" FORCE)
endif()

add_subdirectory(ThirdParty)
add_subdirectory(Source)
if(BUILD_EXAMPLES)
    add_subdirectory(Examples)
endif()
