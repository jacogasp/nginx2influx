#ifndef N2I_INFLUXDB_HPP
#define N2I_INFLUXDB_HPP

#include <boost/json/object.hpp>

#include <array>
#include <condition_variable>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

#include "config.hpp"
#include "queue.hpp"

namespace n2i {

class InfluxDB
{
  using Batch = std::vector<std::string>;
  static constexpr std::array<char const*, 2> s_write_paths{
      "/api/v2/write?org={}&bucket={}", "/api/v3/write_lp?db={}"};

  InfluxDBConfiguration m_config;
  std::string m_path;
  n2i::queue<Batch> m_batch_queue;
  std::jthread m_batch_thread;
  std::condition_variable_any m_wake;
  std::mutex m_wait_mutex;

  std::string make_measurement(boost::json::object const& o) const;
  void process_queue(std::stop_token token);
  bool send_batch(Batch const& batch);
  bool send(std::string const& body);
  void flush();

 public:
  explicit InfluxDB(InfluxDBConfiguration const&);
  void start();
  void stop();
  void dispatch(boost::json::object const&);
};

} // namespace n2i

#endif
