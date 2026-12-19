#include <csignal>
#include <functional>

#include <print>
#include <string_view>
#include <thread>

#include "config.hpp"
#include "influxdb.hpp"
#include "log_parser.hpp"
#include "log_watcher.hpp"
#include "program_options.hpp"

namespace {

std::function<void()> shutdown_handler;
void signal_handler(int)
{
  shutdown_handler();
}

} // namespace

int main(int argc, char** argv)
{
  auto options = n2i::add_program_options(argc, argv);
  auto config  = n2i::load_configuration("./n2i.conf");

  n2i::InfluxDB influxdb{config};
  n2i::LogParser parser{};

  n2i::LogWatcher watcher{options.path, [&](std::string_view s) {
                            auto data = parser(s);
                            influxdb.send(data);
                          }};

  std::thread watcher_t{[&watcher]() { watcher.start(); }};

  std::signal(SIGINT, signal_handler);
  shutdown_handler = [&watcher]() {
    std::println("\nShutting down Nginx2Influx ...");
    watcher.stop();
  };

  watcher_t.join();

  return 0;
}
