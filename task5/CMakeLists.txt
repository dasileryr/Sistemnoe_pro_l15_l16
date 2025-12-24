cmake_minimum_required(VERSION 3.16)
project(Task5)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Concurrent)

qt6_automoc(MOC_OPTIONS -f"main.moc")

add_executable(task5 main.cpp)

target_link_libraries(task5 Qt6::Core Qt6::Widgets Qt6::Concurrent)

