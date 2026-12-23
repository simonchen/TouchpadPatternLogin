cmake_minimum_required(VERSION 3.15)
project(CalendarWidgetPlugin LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(CalendarWidget SHARED
    CalendarWidget.cpp
    CalendarWidget.h
    PatternWidgetSDK.h
)

# ${CMAKE_CURRENT_SOURCE_DIR} 即为 extension_CalWidget/ 目录本身
target_include_directories(CalendarWidget PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(CalendarWidget PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)

set_target_properties(CalendarWidget PROPERTIES
    PREFIX ""
    OUTPUT_NAME "CalendarWidget"
)
