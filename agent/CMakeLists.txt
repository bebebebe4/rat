cmake_minimum_required(VERSION 3.20)
project(agent CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- mbedtls через FetchContent ---
FetchContent_Declare(
  mbedtls
  GIT_REPOSITORY https://github.com/Mbed-TLS/mbedtls.git
  GIT_TAG v3.6.0
  GIT_SHALLOW TRUE
)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(mbedtls)

# --- ixwebsocket с TLS=mbedtls ---
FetchContent_Declare(
  ixwebsocket
  GIT_REPOSITORY https://github.com/machinezone/IXWebSocket.git
  GIT_TAG v11.4.5
  GIT_SHALLOW TRUE
)
set(USE_TLS ON CACHE BOOL "" FORCE)
set(USE_WS ON CACHE BOOL "" FORCE)
set(USE_TESTING OFF CACHE BOOL "" FORCE)
set(USE_ZLIB OFF CACHE BOOL "" FORCE)
set(MBEDTLS_INCLUDE_DIRS "${mbedtls_SOURCE_DIR}/include" CACHE PATH "" FORCE)
set(MBEDTLS_LIBRARY mbedtls CACHE STRING "" FORCE)
set(MBEDX509_LIBRARY mbedx509 CACHE STRING "" FORCE)
set(MBEDCRYPTO_LIBRARY mbedcrypto CACHE STRING "" FORCE)
FetchContent_MakeAvailable(ixwebsocket)

add_executable(agent WIN32 main.cpp)
target_link_libraries(agent PRIVATE
  ixwebsocket
  mbedtls mbedx509 mbedcrypto
  ws2_32 user32 gdi32 shell32 advapi32
)
target_compile_definitions(agent PRIVATE _WIN32_WINNT=0x0A00 UNICODE _UNICODE)
