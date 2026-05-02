cmake_minimum_required(VERSION 3.22.1)

project("nativeguard")

add_library(
        native-guard
        SHARED
        nativeguard.cpp)

find_library(log-lib log)

target_link_libraries(
        native-guard
        ${log-lib})