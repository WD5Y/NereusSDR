cmake_minimum_required(VERSION 3.21)
project(GpuSingleSurfaceProbe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets ShaderTools GuiPrivate)
qt_standard_project_setup()

qt_add_executable(gpu-single-surface-probe main.cpp)

qt_add_shaders(gpu-single-surface-probe "probe_shaders"
    PREFIX "/shaders"
    FILES
        resources/shaders/meter_textured.vert
        resources/shaders/meter_textured.frag
)

target_link_libraries(gpu-single-surface-probe PRIVATE
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::GuiPrivate)
