cmake_minimum_required(VERSION 3.22.1)
project(modmenu CXX C)

add_library(modmenu SHARED main.cpp And64InlineHook.cpp)

target_include_directories(modmenu PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(modmenu PRIVATE -O2 -std=c++17)

find_library(log-lib log)
target_link_libraries(modmenu ${log-lib} EGL GLESv2 android)
