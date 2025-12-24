cmake_minimum_required(VERSION 3.16)
project(Task1)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

qt6_automoc(MOC_OPTIONS -f"main.moc")

add_executable(task1 main.cpp)

target_link_libraries(task1 Qt6::Core Qt6::Widgets)

