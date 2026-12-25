#include <spdlog/common.h>
#include <spdlog/spdlog.h>
#include <yaml-cpp/node/node.h>
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/node/type.h>
#include <yaml-cpp/yaml.h>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <print>
#include <stdexcept>
#include <string>

#include "config.hpp"

namespace {

static n2i::Configuration default_conf{};

inline auto undefined_key_error(std::string_view key)
{
  return std::runtime_error(std::format("key '{}' must be defined", key));
}

inline auto empty_key_error(std::string_view key)
{
  return std::runtime_error(std::format("key '{}' cannot be empty", key));
}

inline auto undefined_section_error(std::string_view section)
{
  return std::runtime_error(
      std::format("section '{}' not found in configuration", section));
}

inline auto null_section_error(std::string_view section)
{
  return std::runtime_error(
      std::format("section '{}' cannot be empty", section));
}

inline auto not_sequence_error(std::string_view key)
{
  return std::runtime_error(std::format("key '{}' must be a sequence", key));
}

inline auto not_map_error(std::string_view key)
{
  return std::runtime_error(std::format("key '{}' must be a map", key));
}

inline int load_influxdb_version(YAML::Node const& node)
{
  auto constexpr key = "version";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    throw undefined_key_error(key);
  }

  if (value.IsNull()) {
    throw empty_key_error(key);
  }

  if (!value.IsScalar()) {
    throw std::runtime_error("key '{}' must be an integer");
  }

  int version = value.as<int>();
  if (version != 2 && version != 3) {
    throw std::runtime_error(
        "influxdb version '{}' not supported. Supported versions: 2, 3");
  }
  return version;
}

inline std::string load_influxdb_organization(YAML::Node const& node)
{
  auto constexpr key = "organization";
  auto const& value  = node[key];
  if (!value.IsDefined()) {
    return "";
  }
  if (value.IsNull()) {
    throw empty_key_error(key);
  }
  return value.as<std::string>("");
}

inline std::string load_influxdb_token(YAML::Node const& node)
{
  auto constexpr key = "token";
  std::string token;

  auto const& token_node = node[key];
  if (!token_node.IsDefined() || token_node.IsNull()) {
    throw std::runtime_error(std::format("influxdb has no property '{}'", key));
  }
  token = token_node.as<std::string>("");

  return token;
}

inline std::string load_influxdb_endpoint(YAML::Node const& node)
{
  auto constexpr key        = "endpoint";
  auto const& endpoint_node = node[key];
  if (!endpoint_node.IsDefined() || endpoint_node.IsNull()) {
    throw std::format("influxdb has no property '{}'", key);
  }
  auto endpoint = endpoint_node.as<std::string>("");
  if (!endpoint.starts_with("http://") && !endpoint.starts_with("https://")) {
    throw std::runtime_error(std::format("'{}' is not a valid URL", endpoint));
  }
  return endpoint;
}

inline std::string load_influxdb_database(YAML::Node const& node)
{
  auto constexpr key        = "database";
  auto const& database_node = node[key];
  if (!database_node.IsDefined() || database_node.IsNull()) {
    throw std::format("influxdb has no property '{}'", key);
  }
  auto const database = database_node.as<std::string>("");
  if (database.empty()) {
    throw std::runtime_error(std::format("'{}' is not a valid name", key));
  }
  return database;
}

inline std::string load_influxdb_measurement_name(YAML::Node const& node)
{
  auto constexpr key = "measure_name";
  auto const& value  = node[key];
  if (!value.IsDefined() || value.IsNull()) {
    return default_conf.influxdb.measurement_name;
  }
  auto measure_name = value.as<std::string>("");
  if (measure_name.empty()) {
    return default_conf.influxdb.measurement_name;
  }
  return measure_name;
}

inline n2i::InfluxDBConfiguration::Tags
load_influxdb_tags(YAML::Node const& node)
{
  auto constexpr key = "tags";
  auto const& value  = node[key];
  if (!value.IsDefined()) {
    throw undefined_key_error(key);
  }

  if (!value.IsSequence()) {
    throw not_sequence_error(key);
  }

  n2i::InfluxDBConfiguration::Tags tags;
  tags.reserve(value.size());
  for (auto&& n : value) {
    tags.push_back(n.as<std::string>(""));
  }
  return tags;
}

inline n2i::InfluxDBConfiguration::Values
load_influxdb_values(YAML::Node const& node)
{
  auto constexpr key = "values";
  auto const& value  = node[key];
  if (!value.IsDefined()) {
    throw undefined_key_error(key);
  }

  if (!value.IsSequence()) {
    throw not_sequence_error(key);
  }

  n2i::InfluxDBConfiguration::Values values;
  values.reserve(value.size());
  for (auto&& n : value) {
    values.push_back(n.as<std::string>(""));
  }
  return values;
}

inline std::size_t load_influxdb_max_batch_size(YAML::Node const& node)
{
  auto constexpr key = "max_batch_size";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    return default_conf.influxdb.max_batch_size;
  }

  if (value.IsNull()) {
    throw empty_key_error(key);
  }

  return value.as<std::size_t>();
}

inline std::size_t load_influxdb_max_queue_size(YAML::Node const& node)
{
  auto constexpr key = "max_batch_queue_size";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    return default_conf.influxdb.max_batch_queue_size;
  }
  if (value.IsNull()) {
    throw empty_key_error(key);
  }
  return value.as<std::size_t>();
}

inline std::chrono::milliseconds
load_influxdb_schedule_delay(YAML::Node const& node)
{
  auto constexpr key = "schedule_delay_millis";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    return default_conf.influxdb.schedule_delay;
  }

  if (value.IsNull()) {
    throw empty_key_error(key);
  }

  auto delay = value.as<int>();
  return std::chrono::milliseconds{delay};
}

inline spdlog::level::level_enum load_log_level(YAML::Node const& node)
{
  auto constexpr key = "log_level";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    auto const& log_level = default_conf.log_level;
    spdlog::info("Log level not provided, using default: {}",
                 spdlog::level::to_string_view(log_level));
    return log_level;
  }

  if (value.IsNull()) {
    throw empty_key_error(key);
  }

  auto const log_level_str  = value.as<std::string>("");
  auto const log_level      = spdlog::level::from_str(log_level_str);
  auto const& default_level = default_conf.log_level;
  if (log_level == spdlog::level::off) {
    spdlog::warn("Log level '{}' not supported, using default: {}",
                 log_level_str, spdlog::level::to_string_view(default_level));
    return default_level;
  }
  return log_level;
}

inline n2i::Path load_log_watcher_path(YAML::Node const& node)
{
  auto constexpr key = "path";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    throw undefined_key_error(key);
  }
  if (value.IsNull()) {
    throw empty_key_error(key);
  }
  auto path = value.as<std::string>("");
  assert(!path.empty());
  if (path.empty()) {
    throw empty_key_error(key);
  }
  return path;
}

inline std::chrono::milliseconds
load_log_watcher_watch_delay(YAML::Node const& node)
{
  auto constexpr key = "watch_delay_millis";
  auto const& value  = node[key];
  if (!value.IsDefined()) {
    return default_conf.log_watcher.watch_delay;
  }
  if (value.IsNull()) {
    throw empty_key_error(key);
  }
  auto delay = value.as<int>();
  return std::chrono::milliseconds{delay};
}

inline n2i::Path load_geo_ip_path(YAML::Node const& node)
{
  auto constexpr key = "db_path";
  auto const& value  = node[key];
  if (!value.IsDefined()) {
    throw undefined_key_error(key);
  }
  if (value.IsNull()) {
    throw empty_key_error(key);
  }
  auto const path = value.as<std::string>("");
  if (path.empty()) {
    throw empty_key_error(key);
  }
  return path;
}

inline auto load_geo_ip_paths(YAML::Node const& node)
{
  auto constexpr key = "paths";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    throw undefined_section_error(key);
  }
  if (!value.IsMap()) {
    throw not_map_error(key);
  }
  std::vector<std::pair<std::string, std::string>> paths;
  paths.reserve(value.size());
  for (auto&& el : value) {
    paths.push_back(
        {el.first.as<std::string>(""), el.second.as<std::string>("")});
  }
  return paths;
}

inline auto load_geo_ip_ip_matchers(YAML::Node const& node)
{
  auto constexpr key = "ip_matchers";
  auto const& value  = node[key];
  if (!value.IsSequence()) {
    throw std::runtime_error("key '{}' must be a list of strings");
  }
  std::vector<std::string> matchers;
  matchers.reserve(value.size());
  for (auto&& n : value) {
    matchers.push_back(n.as<std::string>(""));
  };
  return matchers;
}

} // namespace

namespace n2i {

InfluxDBConfiguration load_influx_configuration(YAML::Node const& root)
{
  auto constexpr key = "influxdb";
  auto const& node   = root[key];
  if (!node.IsDefined()) {
    throw undefined_section_error(key);
  }

  InfluxDBConfiguration influx{
      .version              = load_influxdb_version(node),
      .endpoint             = load_influxdb_endpoint(node),
      .organization         = load_influxdb_organization(node),
      .token                = load_influxdb_token(node),
      .database             = load_influxdb_database(node),
      .measurement_name     = load_influxdb_measurement_name(node),
      .tags                 = load_influxdb_tags(node),
      .values               = load_influxdb_values(node),
      .max_batch_size       = load_influxdb_max_batch_size(node),
      .max_batch_queue_size = load_influxdb_max_queue_size(node),
      .schedule_delay       = load_influxdb_schedule_delay(node) //
  };
  return influx;
}

LogWatcherConfiguration load_log_watcher_configuration(YAML::Node const& root)
{
  auto constexpr key = "log_file";
  auto const& node   = root[key];

  if (!node.IsDefined()) {
    throw undefined_section_error(key);
  }

  if (node.IsNull()) {
    throw null_section_error(key);
  }

  n2i::LogWatcherConfiguration log_file{
      .path        = load_log_watcher_path(node),
      .watch_delay = load_log_watcher_watch_delay(node) //
  };
  return log_file;
}

GeoIPConfiguration load_geo_ip_configuration(YAML::Node const& root)
{
  auto constexpr key = "geo_ip";
  auto const& node   = root[key];

  if (!node.IsDefined()) {
    throw undefined_section_error(key);
  }

  if (node.IsNull()) {
    throw null_section_error(key);
  }
  return {
      .db_path     = load_geo_ip_path(node),       //
      .paths       = load_geo_ip_paths(node),      //
      .ip_matchers = load_geo_ip_ip_matchers(node) //
  };
}

Configuration load_configuration(std::istream& is)
{
  Configuration config;
  YAML::Node const root = YAML::Load(is);
  config.log_level      = load_log_level(root);
  config.influxdb       = load_influx_configuration(root);
  config.geo_ip         = load_geo_ip_configuration(root);
  config.log_watcher    = load_log_watcher_configuration(root);
  return config;
}

Configuration load_configuration(Path const& p)
{
  if (!std::filesystem::exists(p)) {
    std::println("Configuration file '{}' not found, exit.", p.string());
    std::exit(EXIT_FAILURE);
  }

  if (!std::filesystem::is_regular_file(p)) {
    std::println("Cannot open configuration '{}': is not a regular file, exit.",
                 p.string());
    std::exit(EXIT_FAILURE);
  }

  std::ifstream is{p};
  if (!is) {
    std::print("Failed to open configuration file '{}', exit.", p.string());
    std::exit(EXIT_FAILURE);
  }
  return load_configuration(is);
}

} // namespace n2i
