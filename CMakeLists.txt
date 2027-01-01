cmake_minimum_required(VERSION 3.20)
project(unity-build C CXX)

find_package(Clang REQUIRED)
add_executable(unity unity.cpp)
target_include_directories(unity PRIVATE ${CLANG_INCLUDE_DIRS})
target_link_libraries(unity PRIVATE libclang)

add_executable(printer printer.cpp)
target_include_directories(printer PRIVATE ${CLANG_INCLUDE_DIRS})
target_link_libraries(printer PRIVATE libclang)

add_subdirectory(lua-5.5.1)

