#ifndef N2I_INFLUXDB_HPP
#define N2I_INFLUXDB_HPP

#include <boost/json/object.hpp>

#include <queue>
#include <string>
#include <thread>
#include <vector>

#include "config.hpp"

namespace n2i {

class InfluxDB
{
  using Batch = std::vector<std::string>;
  InfluxDBConfiguration m_config;
  std::queue<Batch> m_batches;
  std::jthread m_batch_thread;

  void send(std::string const& body);
  void send_batch(Batch const& batch);

 public:
  explicit InfluxDB(InfluxDBConfiguration const&);
  void start();
  void stop();
  void dispatch(boost::json::object const&);
};

} // namespace n2i

#endif
