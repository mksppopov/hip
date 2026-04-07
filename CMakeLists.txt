cmake_minimum_required(VERSION 3.30)

set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "d0edc3af-4c50-42ea-a356-e2862fe7a444")

project(hip_runtime_viz LANGUAGES CXX HIP)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_HIP_STANDARD 17)
set(CMAKE_HIP_STANDARD_REQUIRED ON)
set(CMAKE_HIP_COMPILER_LAUNCHER "${CMAKE_CURRENT_SOURCE_DIR}/rocm-compat-env.sh"
  CACHE FILEPATH "Launcher that adds compatibility libraries for ROCm compiler tools")

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glfw3 REQUIRED)

set(ROCM_COMPAT_LIBRARY_DIR "/snap/mesa-2404/1165/usr/lib/x86_64-linux-gnu"
  CACHE PATH "Compatibility library directory used for ROCm linker dependencies on Ubuntu 26.04")

if (NOT CMAKE_GENERATOR MATCHES "Ninja|Visual Studio")
  message(FATAL_ERROR "C++ modules need a module-aware generator. Reconfigure with: cmake -G Ninja -B build -DCMAKE_HIP_COMPILER=/opt/rocm/llvm/bin/clang++")
endif()

add_executable(hip_runtime_viz main.cpp hip_interop.cpp kernels.hip)
set_property(TARGET hip_runtime_viz PROPERTY CXX_SCAN_FOR_MODULES ON)
set_property(TARGET hip_runtime_viz PROPERTY CXX_MODULE_STD ON)
target_include_directories(hip_runtime_viz PRIVATE /opt/rocm/include)
target_compile_definitions(hip_runtime_viz PRIVATE __HIP_PLATFORM_AMD__)
target_sources(hip_runtime_viz
  PRIVATE
    FILE_SET CXX_MODULES
    FILES
      opengl.cppm
)

target_link_libraries(hip_runtime_viz
  PRIVATE
    OpenGL::GL
    GLEW::GLEW
    glfw
)
