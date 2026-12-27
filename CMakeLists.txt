cmake_minimum_required(VERSION 3.16)
project(OrganizedHttpServer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(http_server
    src/main.cpp
    src/globals.cpp
    src/utils.cpp
    src/database.cpp
    src/sessions.cpp
    src/http.cpp
    src/static_files.cpp
    src/router.cpp
    src/server.cpp
)

target_include_directories(http_server PRIVATE include)

if(WIN32)
    target_link_libraries(http_server PRIVATE ws2_32 bcrypt sqlite3)
endif()
