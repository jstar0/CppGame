cmake_minimum_required(VERSION 3.16)
project(Game LANGUAGES CXX)

option(CPPGAME_LEGACY "Build the original course game instead of the TUI edition" OFF)
if(NOT CPPGAME_LEGACY)
  include(CTest)
  add_subdirectory(V2.0)
  return()
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fexec-charset=GBK -static-libstdc++ -static-libgcc -g")

file(GLOB SOURCES "src/*.cpp")

include_directories(${PROJECT_SOURCE_DIR}/include)

add_executable(Game ${SOURCES})
