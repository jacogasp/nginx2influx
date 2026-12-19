cmake_minimum_required(VERSION 4.5)

if (NOT DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  message(FATAL_ERROR
  "You must set VCPKG_ROOT env variable or pass CMAKE_TOOLCHAIN_FILE")
endif()

if(DEFINED ENV{VCPKG_ROOT} AND NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE
      "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(Nginx2Influx)

find_package(Boost COMPONENTS json program_options CONFIG REQUIRED)
find_package(httplib CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

add_executable(nginx2influx
  src/main.cpp
  src/config.cpp
  src/influxdb.cpp
  src/log_parser.cpp
  src/log_watcher.cpp
  src/program_options.cpp
  src/types.cpp
)

target_link_libraries(nginx2influx PRIVATE
  Boost::json
  Boost::program_options
  spdlog::spdlog
  httplib::httplib
  yaml-cpp::yaml-cpp
)

if(APPLE)
  target_link_libraries(nginx2influx PRIVATE
    "-framework CFNetwork"
    "-framework CoreFoundation"
    "-framework Security"
  )
endif()
