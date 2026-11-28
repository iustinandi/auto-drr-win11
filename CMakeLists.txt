cmake_minimum_required(VERSION 3.15)

project(DRRTool CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(DRRTool WIN32 
    src/main.cpp
    src/logging.cpp
    src/drr.cpp
    src/power.cpp
    src/tray.cpp
    src/DRRTool.manifest
)

target_link_libraries(DRRTool PRIVATE
    User32
    Shell32
    Gdi32
)