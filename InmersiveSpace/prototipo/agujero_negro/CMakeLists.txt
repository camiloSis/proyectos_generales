cmake_minimum_required(VERSION 3.25)
project(agujero_negro LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de compilacion" FORCE)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
# Si el proyecto principal ya descargó raylib, se usa esa copia (solo lectura).
set(copia "${CMAKE_CURRENT_SOURCE_DIR}/../../build/_deps/raylib-src")
if(NOT DEFINED FETCHCONTENT_SOURCE_DIR_RAYLIB AND EXISTS "${copia}/CMakeLists.txt")
    set(FETCHCONTENT_SOURCE_DIR_RAYLIB "${copia}")
endif()
FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 6.2
    GIT_SHALLOW TRUE
    SYSTEM)
FetchContent_MakeAvailable(raylib)

add_executable(agujero_negro src/main.cpp src/Demo.cpp src/Nave.cpp src/Posproceso.cpp
    src/Recursos.cpp src/Trazador.cpp src/Validacion.cpp)
target_compile_options(agujero_negro PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
target_link_libraries(agujero_negro PRIVATE raylib)

# Los shaders y la fuente se copian junto al ejecutable en cada compilación.
add_custom_target(recursos ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/shaders" "$<TARGET_FILE_DIR:agujero_negro>/shaders"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/fonts" "$<TARGET_FILE_DIR:agujero_negro>/fonts")
