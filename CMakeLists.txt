cmake_minimum_required(VERSION 3.22.1)
project(modmenu CXX C)

set(DOBBY_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(DOBBY_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(DOBBY_BUILD_ANDROID_TESTS OFF CACHE BOOL "" FORCE)

add_subdirectory(dobby dobby_build)

add_library(modmenu SHARED main.cpp)

target_include_directories(modmenu PRIVATE dobby/include)
target_compile_options(modmenu PRIVATE -O2 -std=c++17 -Wno-error)

find_library(log-lib log)
target_link_libraries(modmenu dobby ${log-lib} EGL GLESv2 android)
