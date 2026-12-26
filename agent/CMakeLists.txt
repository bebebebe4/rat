cmake_minimum_required(VERSION 3.20)
project(agent CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
  ixwebsocket
  GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
  GIT_TAG v11.4.5
  GIT_SHALLOW TRUE
)
set(USE_TLS ON CACHE BOOL "" FORCE)
set(USE_WS ON CACHE BOOL "" FORCE)
set(USE_TESTING OFF CACHE BOOL "" FORCE)
set(USE_ZLIB ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(ixwebsocket)

add_executable(agent WIN32 main.cpp)
target_link_libraries(agent PRIVATE ixwebsocket ws2_32 user32 gdi32 shell32 advapi32)
target_compile_definitions(agent PRIVATE _WIN32_WINNT=0x0A00 UNICODE _UNICODE)
