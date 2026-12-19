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

int main(int argc, char** argv)
{
  spdlog::info("Start Nginx2Influx");
  std::signal(SIGINT, signal_handler);

  auto config = n2i::load_configuration("./n2i.conf");

  spdlog::set_level(config.log_level);
  spdlog::info("Log level: {}",
               spdlog::level::to_string_view(spdlog::get_level()));

  n2i::InfluxDB influxdb{config.influxdb};
  n2i::GeoIP geo_ip{config.geo_ip};
  n2i::LogParser parser{};
  auto const callback = [&](auto sv) { influxdb.dispatch(parser(sv)); };
  n2i::LogWatcher watcher{config.log_watcher, callback};

  influxdb.start();
  watcher.start();

  wait_for_sigint();

  spdlog::info("Stopping all threads ...");

  influxdb.stop();
  watcher.stop();

  return 0;
}
