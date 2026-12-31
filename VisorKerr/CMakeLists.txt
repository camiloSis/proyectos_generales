cmake_minimum_required(VERSION 3.24)
project(visor_kerr LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(glfw3 3.3 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(epoxy REQUIRED IMPORTED_TARGET epoxy)

find_package(Threads REQUIRED)

# stb no publica versiones: se fija un commit.
include(FetchContent)
FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7)
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.93.1
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(stb imgui)

# ImGui no trae CMakeLists: se compila aquí, con sus dos conectores para GLFW y OpenGL.
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw ${CMAKE_DL_LIBS})

add_executable(visor_kerr
    src/main.cpp
    src/Camara.cpp
    src/Exportador.cpp
    src/Imagen.cpp
    src/Panel.cpp
    src/Parametros.cpp
    src/Prueba.cpp
    src/Recorrido.cpp
    src/Shader.cpp
    src/Trazador.cpp
    src/Ventana.cpp)
target_include_directories(visor_kerr SYSTEM PRIVATE ${stb_SOURCE_DIR})
target_link_libraries(visor_kerr PRIVATE imgui glfw PkgConfig::epoxy Threads::Threads)
target_compile_options(visor_kerr PRIVATE -Wall -Wextra -Wpedantic)
# Los shaders se leen de la carpeta del proyecto, no de una copia: así F5 ve lo que se acaba de editar.
target_compile_definitions(visor_kerr PRIVATE RAIZ="${CMAKE_SOURCE_DIR}")
