#ifndef N2I_CONFIG_HPP
#define N2I_CONFIG_HPP

#include <istream>
#include <string>

#include "types.hpp"

namespace n2i {

struct InfluxDBConfiguration
{
  std::string endpoint;
  std::string token;
  std::string database;
};

struct Configuration
{
  InfluxDBConfiguration influxdb;
};

Configuration load_configuration(std::istream const&);
Configuration load_configuration(Path const&);

} // namespace n2i

#endif
