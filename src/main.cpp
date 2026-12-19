
#include <csignal>
#include <functional>

#include <print>
#include <thread>

#include "log_watcher.hpp"
#include "program_options.hpp"

namespace {

std::function<void()> shutdown_handler;
void signal_handler(int) { shutdown_handler(); }

} // namespace

void print(std::string s) { std::println("callback: {}", s); }

int main(int argc, char **argv) {
  auto options = n2i::add_program_options(argc, argv);

  n2i::LogWatcher watcher{options.path, print};
  std::thread watcher_t{[&watcher]() { watcher.start(); }};

  std::signal(SIGINT, signal_handler);
  shutdown_handler = [&watcher]() {
    std::println("Shutting down  Nginx2Influx ...");
    watcher.stop();
  };

  watcher_t.join();
  std::println("Bye!");

  return 0;
}
