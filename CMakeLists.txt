cmake_minimum_required(VERSION 4.1)
project(cui_test C)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 23)


file(GLOB SOURCE "Source/*.c")

add_library(glad STATIC External/Source/glad.c)
target_include_directories(glad PUBLIC External/Include)
set_target_properties(glad PROPERTIES EXPORT_COMPILE_COMMANDS OFF)

add_executable(cui_test
        ${SOURCE}
        test.c
)

target_include_directories(cui_test SYSTEM PRIVATE
        External/Include
        Include
)

set_target_properties(cui_test PROPERTIES
        WIN32_EXECUTABLE FALSE
)

target_compile_definitions(cui_test PRIVATE
        SIMD
        GLFW_STATIC
        UNICODE _UNICODE
        __DIR__="${CMAKE_CURRENT_SOURCE_DIR}"
)

find_package(OpenGL REQUIRED)
set(GLFW_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/External/Library/libglfw3.a")
target_link_libraries(cui_test PRIVATE
        glad
        OpenGL::GL
        ${GLFW_LIBRARY}
        opengl32
        gdi32
        user32
        shell32
        shlwapi
)


target_compile_options(cui_test PRIVATE -O3 -march=native)
