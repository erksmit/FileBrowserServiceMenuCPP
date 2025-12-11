cmake_minimum_required(VERSION 4.1)
project(FileBrowserServiceMenuCPP)

set(CMAKE_CXX_STANDARD 26)

add_executable(FileBrowserServiceMenuCPP main.cpp
        internal/api/session.cpp
        internal/api/session.h
)

find_package(nlohmann_json CONFIG REQUIRED)
target_link_libraries(FileBrowserServiceMenuCPP PRIVATE nlohmann_json::nlohmann_json)

find_package(cpr CONFIG REQUIRED)
target_link_libraries(FileBrowserServiceMenuCPP PRIVATE cpr::cpr)
