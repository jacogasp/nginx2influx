#include <csignal>
#include <thread>

#include "config.hpp"
#include "influxdb.hpp"
#include "log_parser.hpp"
#include "log_watcher.hpp"
#include "program_options.hpp"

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
  std::println("\nStopping all threads ...");
}

} // namespace

int main(int argc, char** argv)
{
  std::signal(SIGINT, signal_handler);
  auto options = n2i::add_program_options(argc, argv);
  auto config  = n2i::load_configuration("./n2i.conf");

  n2i::InfluxDB influxdb{config};
  n2i::LogParser parser{};

  n2i::LogWatcher watcher{options.path, [&](auto sv) { //
                            influxdb.dispatch(parser(sv));
                          }};

  influxdb.start();
  watcher.start();
  wait_for_sigint();

  return 0;
}
