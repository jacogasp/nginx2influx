cmake_minimum_required(VERSION 3.31)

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

execute_process(
    COMMAND ${CMAKE_COMMAND} -E create_symlink
        ${CMAKE_BINARY_DIR}/compile_commands.json
        ${CMAKE_SOURCE_DIR}/compile_commands.json
)


file(STRINGS version.txt nginx2influx_version LIMIT_COUNT 1)
string(STRIP "${nginx2influx_version}" nginx2influx_version)

set(NGINX2INFLUX_VERSION ${nginx2influx_version})
set(LINUX_DEBIAN_PACKAGE_VERSION ${nginx2influx_version})
configure_file(src/version.hpp.in ${CMAKE_SOURCE_DIR}/src/version.hpp)

project(Nginx2Influx VERSION ${nginx2influx_version})

find_package(Boost COMPONENTS program_options json CONFIG REQUIRED)
find_package(httplib CONFIG REQUIRED)
find_package(maxminddb CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(spdlog CONFIG REQUIRED)
find_package(yaml-cpp CONFIG REQUIRED)

# Add all warnings
string(APPEND CMAKE_CXX_FLAGS
  " -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wcast-qual"
  " -Wformat=2 -Wundef -Werror=float-equal -Wshadow -Wcast-align -Wunused"
  " -Wnull-dereference -Wdouble-promotion -Wimplicit-fallthrough -Wextra-semi "
  "-Woverloaded-virtual -Wnon-virtual-dtor -Wold-style-cast"
)

add_executable(nginx2influx
  src/main.cpp
  src/config.cpp
  src/geoip.cpp
  src/influxdb.cpp
  src/log_parser.cpp
  src/log_watcher.cpp
  src/types.cpp
  src/queue.cpp
)

target_link_libraries(nginx2influx PRIVATE
  Boost::json
  Boost::program_options
  httplib::httplib
  maxminddb::maxminddb
  spdlog::spdlog
  yaml-cpp::yaml-cpp
)

target_compile_definitions(nginx2influx PRIVATE CPPHTTPLIB_OPENSSL_SUPPORT)

if(APPLE)
  target_link_libraries(nginx2influx PRIVATE
    "-framework CFNetwork"
    "-framework CoreFoundation"
    "-framework Security"
  )
endif()

set_property(TARGET nginx2influx PROPERTY DEBUG_POSTFIX "_debug")

install(TARGETS nginx2influx RUNTIME DESTINATION bin)
install(FILES packaging/nginx2influx.service DESTINATION lib/systemd/system)
install(FILES packaging/n2i.conf DESTINATION /etc/nginx2influx)

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "nginx2influx")
set(CPACK_PACKAGE_VERSION ${LINUX_DEBIAN_PACKAGE_VERSION})
set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER
  "Jacopo Gasparetto <jacopo.gasparetto@gmail.com>")
set(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA
  "${CMAKE_CURRENT_SOURCE_DIR}/packaging/conffiles")

include(CPack)
