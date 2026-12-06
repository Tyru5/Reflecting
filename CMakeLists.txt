cmake_minimum_required(VERSION 3.25)
project(Reflecting LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(PNG 1.6 REQUIRED)
find_package(Threads REQUIRED)
include(FetchContent)

find_package(Eigen3 3.4...<6 QUIET CONFIG)
if(NOT TARGET Eigen3::Eigen)
  FetchContent_Declare(eigen
    URL https://gitlab.com/libeigen/eigen/-/archive/5.0.1/eigen-5.0.1.tar.gz
    URL_HASH SHA256=e9c326dc8c05cd1e044c71f30f1b2e34a6161a3b6ecf445d56b53ff1669e3dec
    SOURCE_SUBDIR Eigen
  )
  # Eigen is header-only. Its headers directory has no CMakeLists.txt.
  FetchContent_MakeAvailable(eigen)
  add_library(Eigen3::Eigen INTERFACE IMPORTED)
  target_include_directories(Eigen3::Eigen INTERFACE "${eigen_SOURCE_DIR}")
endif()

FetchContent_Declare(tinyobjloader
  URL https://codeload.github.com/tinyobjloader/tinyobjloader/tar.gz/refs/tags/v2.0.0rc13
  URL_HASH SHA256=0feb92b838f8ce4aa6eb0ccc32dff30cb64a891e0ec3bde837fca49c78d44334
  SYSTEM
)
FetchContent_MakeAvailable(tinyobjloader)

add_executable(raytracer
  raytracer.cpp
  Camera.cpp
  ModelObject.cpp
  Renderer.cpp
  Scene.cpp
)
target_compile_features(raytracer PRIVATE cxx_std_20)
set_target_properties(raytracer PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(raytracer PRIVATE Eigen3::Eigen PNG::PNG Threads::Threads tinyobjloader)
if(MSVC)
  target_compile_options(raytracer PRIVATE /W4)
else()
  target_compile_options(raytracer PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
