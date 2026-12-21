#ifndef N2I_CONFIG_HPP
#define N2I_CONFIG_HPP

#include <chrono>
#include <istream>
#include <string>
#include <vector>

#include "types.hpp"
#include <spdlog/common.h>

namespace n2i {

struct InfluxDBConfiguration
{
  using Tags   = std::vector<std::string>;
  using Values = std::vector<std::string>;

  int version{2};
  std::string endpoint;
  std::string organization;
  std::string token;
  std::string database;
  std::string measurement_name{"nginx2influx"};
  Tags tags;
  Values values;
  std::size_t max_batch_size{5};
  std::size_t max_batch_queue_size{50};
  std::chrono::milliseconds schedule_delay{1000};
};

struct LogWatcherConfiguration
{
  Path path;
  std::chrono::milliseconds watch_delay{1000};
};

struct GeoIPConfiguration
{
  Path db_path;
  std::vector<std::pair<std::string, std::string>> paths;
  std::vector<std::string> ip_matchers;
};

struct Configuration
{
  InfluxDBConfiguration influxdb;
  LogWatcherConfiguration log_watcher;
  GeoIPConfiguration geo_ip;
  spdlog::level::level_enum log_level;
};

Configuration load_configuration(std::istream const&);
Configuration load_configuration(Path const&);

} // namespace n2i

#endif
