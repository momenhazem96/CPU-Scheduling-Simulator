cmake_minimum_required(VERSION 3.16)
project(OSScheduler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# مع MSVC لازم نقوله إن الملفات UTF-8 (عشان الرموز والتعليقات العربي)
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)

include_directories(core gui)

# البرنامج الرئيسي (Qt)
add_executable(OSScheduler
    gui/main.cpp
    gui/mainwindow.h
    gui/mainwindow.cpp
    gui/ganttwidget.h
    gui/ganttwidget.cpp
    core/process.h
    core/scheduler.h
    core/scheduler.cpp
)
target_link_libraries(OSScheduler PRIVATE Qt6::Widgets)
if(WIN32)
    set_target_properties(OSScheduler PROPERTIES WIN32_EXECUTABLE ON)
endif()

# برنامج اختبار الخوارزميات في الـ console (من غير Qt)
add_executable(core_test core/test_console.cpp core/scheduler.cpp)
