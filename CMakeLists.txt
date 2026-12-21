cmake_minimum_required(VERSION 3.20)
project(hoi4_ime_fix LANGUAGES C)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Windows")
    message(FATAL_ERROR "hoi4_ime_ui must be built for Windows")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "hoi4_ime_ui requires a 64-bit toolchain")
endif()

add_library(hoi4_ime_ui SHARED src/hoi4_ime_ui.c)

set_target_properties(hoi4_ime_ui PROPERTIES
    PREFIX ""
    OUTPUT_NAME "hoi4_ime_ui"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
)

target_link_libraries(hoi4_ime_ui PRIVATE kernel32)
if(MSVC)
    target_compile_options(hoi4_ime_ui PRIVATE "/GS-")
else()
    target_compile_options(hoi4_ime_ui PRIVATE "-fno-builtin")
endif()

if(MSVC)
    target_link_options(hoi4_ime_ui PRIVATE "/ENTRY:DllMainCRTStartup" "/NODEFAULTLIB")
else()
    target_link_options(hoi4_ime_ui PRIVATE "-nostdlib" "-Wl,--entry,DllMainCRTStartup")
endif()

install(TARGETS hoi4_ime_ui RUNTIME DESTINATION plugins)
