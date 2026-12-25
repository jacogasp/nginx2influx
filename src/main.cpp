#include <boost/json.hpp>
#include <boost/json/object.hpp>
#include <boost/program_options.hpp>
#include <boost/program_options/detail/parsers.hpp>
#include <boost/program_options/options_description.hpp>
#include <boost/program_options/variables_map.hpp>
#include <spdlog/common.h>
#include <spdlog/spdlog.h>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

#include "config.hpp"
#include "geoip.hpp"
#include "influxdb.hpp"
#include "log_parser.hpp"
#include "log_watcher.hpp"
#include "version.hpp"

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
    auto maybe_obj = m_parser(sv);
    if (!maybe_obj.has_value()) {
      return;
    }
    auto& obj               = *maybe_obj;
    auto const& ip_matchers = m_geo_ip.config().ip_matchers;
    bool found{false};
    for (auto&& matcher : ip_matchers) {
      if (obj.contains(matcher)) {
        auto const& ip_addr = obj[matcher].as_string();
        if (ip_addr.empty()) {
          continue;
        }
        auto const ip_data = m_geo_ip.query_ip(ip_addr);
        for (auto&& [key, value] : ip_data) {
          obj.insert_or_assign(key, value);
        }
        spdlog::debug("selected '{}' ip matcher", matcher);
        found = true;
        break;
      }
      if (!found) {
        spdlog::warn("no ip address matcher not found, skip geo ip lookup");
      }
    }
    m_influxdb.dispatch(obj);
  }
};

namespace po = boost::program_options;
namespace fs = std::filesystem;

int main(int argc, char* argv[])
{
  std::string config_file;
  po::options_description desc{"Allowed options"};
  desc.add_options()("help,h", "show this help message")(
      "config,c",
      po::value<std::string>(&config_file)->default_value("n2i.conf"),
      "configuration file");

  po::variables_map vm;
  po::store(po::parse_command_line(argc, argv, desc), vm);
  po::notify(vm);

  if (vm.count("help")) {
    desc.print(std::cout);
    return EXIT_SUCCESS;
  }

  auto config = n2i::load_configuration(config_file);

  spdlog::info("Start Nginx2Influx v{} using config file '{}'", n2i::VERSION,
               fs::absolute(config_file).string());
  std::signal(SIGINT, signal_handler);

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
