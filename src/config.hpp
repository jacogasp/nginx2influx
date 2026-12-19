#ifndef N2I_CONFIG_HPP
#define N2I_CONFIG_HPP

#include <chrono>
#include <istream>
#include <string>

#include "types.hpp"

namespace n2i {

struct InfluxDBConfiguration
{
  std::string endpoint;
  std::string token;
  std::string database;
  std::size_t max_batch_size{5};
  std::chrono::milliseconds schedule_delay{1000};
};

struct Configuration
{
  InfluxDBConfiguration influxdb;
};

Configuration load_configuration(std::istream const&);
Configuration load_configuration(Path const&);

} // namespace n2i

#endif
