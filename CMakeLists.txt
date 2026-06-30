cmake_minimum_required(VERSION 3.10)
project(SysMonCLI VERSION 1.0.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
include_directories(include)
set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
set(SOURCES
    src/main.cpp
    src/Process.cpp
    src/ProcReader.cpp
    src/Monitor.cpp
    src/Server.cpp
    src/Database.cpp
)
add_executable(SysMonCLI ${SOURCES})
target_link_libraries(SysMonCLI PRIVATE Threads::Threads sqlite3)