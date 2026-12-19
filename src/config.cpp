#include <cstdlib>
#include <format>
#include <stdexcept>

#include "config.hpp"

namespace {

inline std::string load_influxdb_token() {
  constexpr auto key = "N2I_INFLUXDB3_AUTH_TOKEN";
  auto const value = std::getenv(key);
  if (!value) {
    throw std::runtime_error(
        std::format("environment variable '{}' not found'", key));
  }
  std::string token{value};
  if (!token.starts_with("apiv3_")) {
    throw std::runtime_error(std::format("'{}' must start with 'apiv3_'", key));
  }
  return token;
}

inline std::string load_influxdb_endpoint() {
  constexpr auto key = "N2I_INFLUXDB3_ENDPOINT";
  auto const value = std::getenv(key);
  if (!value) {
    throw std::runtime_error(
        std::format("environment variable '{}' not found'", key));
  }
  std::string endpoint{value};
  if (!endpoint.starts_with("http://") && !endpoint.starts_with("https://")) {
    throw std::runtime_error(std::format("'{}' is not a valid URL", key));
  }
  return endpoint;
}

inline std::string get_influxdb_database() {
  constexpr auto key = "N2I_INFLUXDB3_DATABASE";
  auto const value = std::getenv(key);
  if (!value) {
    throw std::runtime_error(
        std::format("environment variable '{}' not found'", key));
  }
  std::string database{value};
  if (database.empty()) {
    throw std::runtime_error(std::format("'{}' is not a valid name", key));
  }
  return database;
}

} // namespace

namespace n2i {

Configuration load_configuration() {
  return {
      .influxdb_endpoint = load_influxdb_endpoint(),
      .influxdb_token = load_influxdb_token(),
      .influxdb_database = get_influxdb_database() //
  };
}

} // namespace n2i
