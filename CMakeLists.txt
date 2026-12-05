cmake_minimum_required(VERSION 3.20)
project(sv_imgui LANGUAGES C CXX)

option(SV_IMGUI_BUILD_TESTS "Build SV extension regression tests" ON)
option(SV_IMGUI_BUILD_DX12_DEMO "Build the Win32/DirectX12 requirements demo" ${WIN32})
set(SV_IMGUI_RICH_MD_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../imgui_rich_md"
    CACHE PATH "Path to the companion imgui_rich_md checkout")

add_library(imgui STATIC imgui.cpp imgui_draw.cpp imgui_tables.cpp imgui_widgets.cpp)
target_include_directories(imgui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(imgui PUBLIC cxx_std_17)

if(NOT EXISTS "${SV_IMGUI_RICH_MD_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Set SV_IMGUI_RICH_MD_DIR to the companion imgui_rich_md checkout.")
endif()
# The initial release deliberately excludes executable diagram renderers,
# programming-language tokenizers, transclusion, and network image downloads.
set(IMGUI_RICHMD_WITH_CODE_EDITOR OFF CACHE BOOL "" FORCE)
set(IMGUI_RICHMD_WITH_LATEX OFF CACHE BOOL "" FORCE)
set(IMGUI_RICHMD_WITH_DOWNLOAD_IMAGES OFF CACHE BOOL "" FORCE)
set(IMGUI_RICHMD_WITH_MERMAID OFF CACHE BOOL "" FORCE)
set(IMGUI_RICHMD_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(IMGUI_RICHMD_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${SV_IMGUI_RICH_MD_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/rich_md")

add_library(sv_imgui STATIC sv/sv_markdown.cpp sv/sv_markdown_highlight.cpp sv/sv_windows.cpp sv/sv_controls.cpp sv/sv_calendar.cpp sv/sv_context.cpp)
target_include_directories(sv_imgui PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_features(sv_imgui PUBLIC cxx_std_17)
target_link_libraries(sv_imgui PUBLIC imgui imgui_rich_md)
# md4c is also used to derive edit spans directly from the original source.
if(EXISTS "${SV_IMGUI_RICH_MD_DIR}/external/md4c/src/md4c.h")
    target_include_directories(sv_imgui PRIVATE "${SV_IMGUI_RICH_MD_DIR}/external/md4c/src")
elseif(DEFINED imgui_richmd_md4c_SOURCE_DIR)
    target_include_directories(sv_imgui PRIVATE "${imgui_richmd_md4c_SOURCE_DIR}/src")
else()
    # FetchContent variables are scoped to the renderer subdirectory.
    include(FetchContent)
    FetchContent_GetProperties(imgui_richmd_md4c)
    target_include_directories(sv_imgui PRIVATE "${imgui_richmd_md4c_SOURCE_DIR}/src")
endif()

if(MSVC)
    target_compile_options(imgui PRIVATE /utf-8)
    target_compile_options(imgui_rich_md PRIVATE /utf-8)
    target_compile_options(sv_imgui PUBLIC /utf-8)
    target_compile_options(sv_imgui PRIVATE /W4)
else()
    target_compile_options(sv_imgui PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(SV_IMGUI_BUILD_TESTS)
    enable_testing()
    foreach(module markdown window controls highlight calendar control_context)
        add_executable(sv_${module}_tests "sv/tests/${module}_tests.cpp" sv/tests/test_runtime.cpp)
        target_link_libraries(sv_${module}_tests PRIVATE sv_imgui)
        if(module STREQUAL "calendar" OR module STREQUAL "control_context")
            target_sources(sv_${module}_tests PRIVATE backends/imgui_impl_null.cpp)
        endif()
        add_test(NAME sv_${module} COMMAND sv_${module}_tests)
        set_tests_properties(sv_${module} PROPERTIES TIMEOUT 30)
    endforeach()
    add_executable(sv_integration_tests
        sv/tests/integration_tests.cpp sv/tests/test_runtime.cpp sv/sv_demo.cpp backends/imgui_impl_null.cpp)
    target_link_libraries(sv_integration_tests PRIVATE sv_imgui)
    add_test(NAME sv_integration COMMAND sv_integration_tests)
    add_executable(sv_context_tests
        sv/tests/context_tests.cpp sv/tests/test_runtime.cpp backends/imgui_impl_null.cpp)
    target_link_libraries(sv_context_tests PRIVATE sv_imgui)
    add_test(NAME sv_context COMMAND sv_context_tests)
    set_tests_properties(sv_integration sv_context PROPERTIES TIMEOUT 30)
endif()

if(SV_IMGUI_BUILD_DX12_DEMO)
    if(NOT WIN32)
        message(FATAL_ERROR "The DX12 demonstration requires Windows.")
    endif()
    add_executable(sv_imgui_demo
        examples/example_win32_directx12/main.cpp
        sv/sv_demo.cpp imgui_demo.cpp
        backends/imgui_impl_win32.cpp backends/imgui_impl_dx12.cpp)
    target_include_directories(sv_imgui_demo PRIVATE backends)
    target_compile_definitions(sv_imgui_demo PRIVATE SV_IMGUI_DEMO UNICODE _UNICODE)
    target_link_libraries(sv_imgui_demo PRIVATE sv_imgui d3d12 d3dcompiler dxgi dwmapi)
endif()
