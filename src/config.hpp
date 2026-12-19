#ifndef N2I_CONFIG_HPP
#define N2I_CONFIG_HPP

#include <string>

namespace n2i {

struct Configuration {
  std::string influxdb_endpoint;
  std::string influxdb_token;
  std::string influxdb_database;
};

Configuration load_configuration();

} // namespace n2i

#endif
