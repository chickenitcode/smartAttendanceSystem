cmake_minimum_required(VERSION 3.16)

project(SmartAttendance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
find_package(OpenCV REQUIRED)

add_executable(SmartAttendance
    src/main.cpp
    src/DatabaseManager.cpp
    src/MainWindow.cpp
    include/DatabaseManager.h
    include/MainWindow.h
)

target_include_directories(SmartAttendance PRIVATE
    ${OpenCV_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(SmartAttendance PRIVATE
    Qt6::Widgets
    Qt6::Sql
    ${OpenCV_LIBS}
)
