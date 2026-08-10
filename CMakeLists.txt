cmake_minimum_required(VERSION 3.20)
project(core CXX)

option(CORE_DEBUG "Enable debug self-tests and health report" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG ${CMAKE_SOURCE_DIR}/bin)

set(CORE_IMGUI_DIR ${CMAKE_SOURCE_DIR}/third_party/imgui)
set(CORE_MINHOOK_INCLUDE ${CMAKE_SOURCE_DIR}/third_party/minhook/lib/include)
set(CORE_MINHOOK_LIB ${CMAKE_SOURCE_DIR}/third_party/minhook/lib/lib)

set(CORE_SOURCES
    ${CMAKE_SOURCE_DIR}/src/main.cpp
    ${CMAKE_SOURCE_DIR}/src/dllmain.cpp
    ${CMAKE_SOURCE_DIR}/src/runtime.cpp
    ${CMAKE_SOURCE_DIR}/src/core/context.cpp
    ${CMAKE_SOURCE_DIR}/src/console.cpp
    ${CMAKE_SOURCE_DIR}/src/crashlog.cpp
    ${CMAKE_SOURCE_DIR}/src/hooks/detours.cpp
    ${CMAKE_SOURCE_DIR}/src/render/d3d9_hook.cpp
    ${CMAKE_SOURCE_DIR}/src/render/renderer.cpp
    ${CMAKE_SOURCE_DIR}/src/render/menu.cpp
    ${CMAKE_SOURCE_DIR}/src/sdk/interfaces.cpp
    ${CMAKE_SOURCE_DIR}/src/sdk/interfaces/cvar_api.cpp
    ${CMAKE_SOURCE_DIR}/src/sdk/interfaces/lua_api.cpp
    ${CMAKE_SOURCE_DIR}/src/sdk/memory/memory.cpp
    ${CMAKE_SOURCE_DIR}/src/sdk/netvars/netvar_manager.cpp
    ${CMAKE_SOURCE_DIR}/src/sdk/verify.cpp
)

set(CORE_IMGUI_SOURCES
    ${CORE_IMGUI_DIR}/imgui.cpp
    ${CORE_IMGUI_DIR}/imgui_demo.cpp
    ${CORE_IMGUI_DIR}/imgui_draw.cpp
    ${CORE_IMGUI_DIR}/imgui_tables.cpp
    ${CORE_IMGUI_DIR}/imgui_widgets.cpp
    ${CORE_IMGUI_DIR}/backends/imgui_impl_dx9.cpp
    ${CORE_IMGUI_DIR}/backends/imgui_impl_win32.cpp
)

add_library(core SHARED ${CORE_SOURCES} ${CORE_IMGUI_SOURCES})

target_include_directories(core PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
    ${CORE_IMGUI_DIR}
    ${CORE_IMGUI_DIR}/backends
    ${CORE_MINHOOK_INCLUDE}
)

target_compile_definitions(core PRIVATE
    IMGUI_IMPL_WIN32_DISABLE_GAMEPAD
)

if(CORE_DEBUG)
    target_compile_definitions(core PRIVATE CORE_DEBUG)
endif()

if(MSVC)
    target_compile_options(core PRIVATE /W4 /permissive-)
endif()

target_link_directories(core PRIVATE ${CORE_MINHOOK_LIB})
target_link_libraries(core PRIVATE d3d9 libMinHook.x64)
