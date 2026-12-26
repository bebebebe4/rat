cmake_minimum_required(VERSION 3.20)
project(agent CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ixwebsocket CONFIG REQUIRED)

add_executable(agent WIN32 main.cpp)
target_link_libraries(agent PRIVATE ixwebsocket::ixwebsocket ws2_32 user32 gdi32)
target_compile_definitions(agent PRIVATE _WIN32_WINNT=0x0A00 UNICODE _UNICODE)
