cmake_minimum_required(VERSION 3.10)
project(call_uav_algorithm)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find Qt5 Core (needed for QLibrary, QString, etc.)
find_package(Qt5 COMPONENTS Core REQUIRED)

add_executable(call_uav_algorithm main.cpp)

target_link_libraries(call_uav_algorithm Qt5::Core)
