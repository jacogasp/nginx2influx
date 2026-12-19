#include <yaml-cpp/node/node.h>
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/yaml.h>
#include <chrono>
#include <cstddef>
#include <format>
#include <fstream>
#include <stdexcept>
#include <string>

#include "config.hpp"

namespace {

inline std::string load_influxdb_token(YAML::Node const& node)
{
  auto constexpr key = "token";
  std::string token;

  auto const& token_node = node[key];
  if (!token_node.IsDefined() || token_node.IsNull()) {
    throw std::runtime_error(std::format("influxdb has no property '{}'", key));
  }
  token = token_node.as<std::string>("");

  if (!token.starts_with("apiv3_")) {
    throw std::runtime_error(std::format("'{}' must start with 'apiv3_'", key));
  }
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

inline std::string get_influxdb_database(YAML::Node const& node)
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

inline std::optional<std::size_t>
maybe_influxdb_max_batch_size(YAML::Node const& node)
{
  auto constexpr key = "max_batch_size";
  auto const& value  = node[key];
  std::size_t batch_size;

  if (!value.IsDefined()) {
    return std::nullopt;
  }

  if (value.IsNull()) {
    throw std::runtime_error(std::format("key '{}' cannot be empty", key));
  }

  return value.as<std::size_t>();
}

inline std::optional<std::chrono::milliseconds>
maybe_influxdb_schedule_delay(YAML::Node const& node)
{
  auto constexpr key = "schedule_delay_millis";
  auto const& value  = node[key];

  if (!value.IsDefined()) {
    return std::nullopt;
  }

  if (value.IsNull()) {
    throw std::runtime_error(std::format("key '{}' cannot be empty", key));
  }

  auto delay = value.as<int>();
  return std::chrono::milliseconds{delay};
}

} // namespace

namespace n2i {

InfluxDBConfiguration load_influx_configuration(YAML::Node const& node)
{
  InfluxDBConfiguration influx{
      .endpoint = load_influxdb_endpoint(node),
      .token    = load_influxdb_token(node),
      .database = get_influxdb_database(node) //
  };
  if (auto max_batch_size = maybe_influxdb_max_batch_size(node)) {
    influx.max_batch_size = *max_batch_size;
  }
  if (auto schedule_delay = maybe_influxdb_schedule_delay(node)) {
    influx.schedule_delay = *schedule_delay;
  }
  return influx;
}

Configuration load_configuration(std::istream& is)
{
  Configuration config;
  YAML::Node const node = YAML::Load(is);
  {
    auto constexpr key = "influxdb";
    auto const& value  = node[key];
    if (!value.IsDefined()) {
      throw std::runtime_error(
          std::format("section '{}' not found in configuration", key));
    }
    config.influxdb = load_influx_configuration(value);
  }
  return config;
}

Configuration load_configuration(Path const& p)
{
  std::ifstream is{p};
  if (!is) {
    throw std::runtime_error(
        std::format("cannot open configuration file '{}'", p.string()));
  }
  return load_configuration(is);
}

} // namespace n2i
