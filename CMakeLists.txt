cmake_minimum_required(VERSION 3.16)
project(hexlens-cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_library(hexlens_core STATIC src/core.cpp)
target_include_directories(hexlens_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(hexlens_core PRIVATE -Wall -Wextra)

add_executable(hexlens src/main.cpp)
target_compile_options(hexlens PRIVATE -Wall -Wextra)
target_link_libraries(hexlens PRIVATE hexlens_core)

enable_testing()
add_executable(hexlens_tests tests/test_hexlens.cpp)
target_compile_options(hexlens_tests PRIVATE -Wall -Wextra)
target_link_libraries(hexlens_tests PRIVATE hexlens_core)
add_test(NAME hexlens_tests COMMAND hexlens_tests)

option(BUILD_GUI "Build the Dear ImGui GUI frontend (hexlens-gui)" OFF)
if(BUILD_GUI)
    include(FetchContent)
    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.90.9
    )
    FetchContent_MakeAvailable(imgui)

    find_package(glfw3 REQUIRED)
    find_package(OpenGL REQUIRED)

    add_executable(hexlens-gui
        src/gui_main.cpp
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp
    )
    target_include_directories(hexlens-gui PRIVATE
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends
    )
    target_compile_options(hexlens-gui PRIVATE -Wall -Wextra)
    target_link_libraries(hexlens-gui PRIVATE hexlens_core glfw OpenGL::GL)
endif()
