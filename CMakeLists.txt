cmake_minimum_required(VERSION 3.16)

if (NOT DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  message(FATAL_ERROR "You must set VCPKG_ROOT env variable or pass CMAKE_TOOLCHAIN_FILE")
endif()

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()


set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(Nginx2Influx)

find_package(Boost COMPONENTS program_options CONFIG REQUIRED)

add_executable(nginx2influx
  src/main.cpp
  src/log_watcher.cpp
  src/program_options.cpp
  src/types.cpp
)

target_link_libraries(nginx2influx Boost::program_options)
