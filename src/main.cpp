#include <boost/json.hpp>
#include <boost/json/object.hpp>
#include <spdlog/common.h>
#include <spdlog/spdlog.h>
#include <csignal>
#include <thread>

#include "config.hpp"
#include "geoip.hpp"
#include "influxdb.hpp"
#include "log_parser.hpp"
#include "log_watcher.hpp"

namespace {

std::sig_atomic_t volatile sigint_received = 0;

void signal_handler(int)
{
  sigint_received = 1;
}

void wait_for_sigint()
{
  using namespace std::chrono_literals;
  while (!sigint_received) {
    std::this_thread::sleep_for(100ms);
  }
}

} // namespace

class Dispatcher
{
  n2i::LogParser m_parser;
  n2i::InfluxDB& m_influxdb;
  n2i::GeoIP const& m_geo_ip;

 public:
  explicit Dispatcher(n2i::InfluxDB& influxdb, n2i::GeoIP const& geo_ip)
      : m_influxdb{influxdb}
      , m_geo_ip{geo_ip}
  {}
  void operator()(std::string_view sv)
  {
    if (auto maybe_obj = m_parser(sv)) {
      auto& obj             = *maybe_obj;
      auto constexpr ip_key = "remote_addr";
      if (obj.contains(ip_key)) {
        auto const& ip_addr = obj["remote_addr"].as_string();
        auto const ip_data  = m_geo_ip.query_ip(ip_addr);
        for (auto&& [key, value] : ip_data) {
          obj.insert_or_assign(key, value);
        }
      } else {
        spdlog::warn("ip address key '{}' not found, skip geo ip lookup",
                     ip_key);
      }
      m_influxdb.dispatch(obj);
    }
  }
};

int main()
{
  spdlog::info("Start Nginx2Influx");
  std::signal(SIGINT, signal_handler);

  auto config = n2i::load_configuration("./n2i.conf");

  spdlog::set_level(config.log_level);
  spdlog::info("Log level: {}",
               spdlog::level::to_string_view(spdlog::get_level()));

  n2i::InfluxDB influxdb{config.influxdb};
  n2i::GeoIP geo_ip{config.geo_ip};
  Dispatcher dispatcher{influxdb, geo_ip};
  n2i::LogWatcher watcher{config.log_watcher, dispatcher};

  influxdb.start();
  watcher.start();

  wait_for_sigint();

  spdlog::info("Stopping all threads ...");

  influxdb.stop();
  watcher.stop();

  return 0;
}
