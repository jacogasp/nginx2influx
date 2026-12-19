#ifndef N2I_INFLUXDB_HPP
#define N2I_INFLUXDB_HPP

#include <boost/json/object.hpp>

#include <string>

#include "config.hpp"

namespace n2i {

class InfluxDB
{
  std::string m_endpoint;
  std::string m_token;
  std::string m_database;

 public:
  explicit InfluxDB(Configuration const&);
  void send(boost::json::object const&);
};

} // namespace n2i

#endif
