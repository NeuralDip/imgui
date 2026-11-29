# Example usage:
#  mkdir build
#  cd build
#  cmake -G "Visual Studio 17 2022" -A x64 ..
#  cmake --build . --config Debug

cmake_minimum_required(VERSION 3.10)
project(imgui_example_win32_directx12 CXX)

if(NOT WIN32)
    message(FATAL_ERROR "This example only supports Windows (Win32 + DirectX 12).")
endif()

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 11)

# Dear ImGui root
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../..)

# Sources
set(SOURCES
    main.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx12.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
)

add_executable(example_win32_directx12 ${SOURCES})

target_include_directories(example_win32_directx12 PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_compile_definitions(example_win32_directx12 PRIVATE
    UNICODE
    _UNICODE
)

# /utf-8 source and execution charset flag (MSVC)
if(MSVC)
    target_compile_options(example_win32_directx12 PRIVATE /utf-8)
endif()

# DirectX 12 and related system libraries (always available on Windows 10+)
target_link_libraries(example_win32_directx12 PRIVATE
    d3d12.lib
    d3dcompiler.lib
    dxgi.lib
    dwmapi.lib
)
