cmake_minimum_required(VERSION 3.15)
project(GeminiLiveOverlay CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(GeminiLiveOverlay WIN32 main.cpp)

target_link_libraries(GeminiLiveOverlay PRIVATE gdiplus windowsapp)
