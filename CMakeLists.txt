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
    # 无 CRT：关闭栈检查，并按 UTF-8 读取中文日志/状态字符串。
    target_compile_options(hoi4_ime_ui PRIVATE "/GS-" "/utf-8")
    target_link_options(hoi4_ime_ui PRIVATE "/ENTRY:DllMainCRTStartup" "/NODEFAULTLIB")
else()
    # CMake 默认会追加 uuid 等 Windows 库，Zig 0.13 下会间接触发 CRT；这里只保留显式链接的 kernel32。
    set(CMAKE_C_STANDARD_LIBRARIES "" CACHE STRING "" FORCE)
    target_compile_options(hoi4_ime_ui PRIVATE "-fno-builtin")
    target_link_options(hoi4_ime_ui PRIVATE "-nostdlib" "-Wl,--entry,DllMainCRTStartup")
endif()

install(TARGETS hoi4_ime_ui RUNTIME DESTINATION plugins)
