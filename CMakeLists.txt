cmake_minimum_required(VERSION 4.1)

project(FileBrowserServiceMenuCPP)

include(FetchContent)

set(CMAKE_CXX_STANDARD 26)
set(JSON_BuildTests OFF CACHE INTERNAL "")

find_package(OpenSSL REQUIRED)

FetchContent_Declare(
        cpr
        GIT_REPOSITORY https://github.com/libcpr/cpr
        GIT_TAG 1.11.0
)

FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json
        GIT_TAG v3.12.0
)

FetchContent_MakeAvailable(cpr nlohmann_json)

add_executable(FileBrowserServiceMenuCPP
        main.cpp
        internal/api/session.cpp
        internal/api/session.h
)

target_link_libraries(FileBrowserServiceMenuCPP
        PRIVATE
        nlohmann_json::nlohmann_json
        cpr::cpr
        OpenSSL::SSL
        OpenSSL::Crypto
)