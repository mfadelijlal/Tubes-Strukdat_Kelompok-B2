cmake_minimum_required(VERSION 3.16)
project(KamusGimmickCpp VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(kamus_app src/main.cpp)
target_include_directories(kamus_app PRIVATE include)