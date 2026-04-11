cmake_minimum_required(VERSION 3.28)
project(order_book)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(order_book main.cpp MappedFile.h Messages.h
        OrderBook.cpp
        utils.h)

target_compile_options(order_book PRIVATE
    $<$<CONFIG:Release>:-O3 -march=native>
)
