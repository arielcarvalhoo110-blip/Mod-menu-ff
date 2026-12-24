cmake_minimum_required(VERSION 3.22.1)
project(modmenu CXX)

add_library(modmenu SHARED main.cpp)

target_compile_options(modmenu PRIVATE -O2 -std=c++17)
find_library(log-lib log)
target_link_libraries(modmenu ${log-lib} dl android)
