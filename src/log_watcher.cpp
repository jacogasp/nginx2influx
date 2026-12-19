#include <fstream>
#include <ios>
#include <print>
#include <string>
#include <thread>

#include "log_watcher.hpp"

namespace n2i {

using File = std::fstream;

File open(Path const &path) {
  if (!std::filesystem::exists(path)) {
    throw std::runtime_error(std::format("file '{}' not found", path.string()));
  }

  File fs{path};

  if (!fs.is_open()) {
    throw std::runtime_error(
        std::format("failed to open file '{}'", path.string()));
  }
  return fs;
}

void LogWatcher::start() {
  std::println("Start watching {} ...", m_path.string());
  m_running = true;
  tail();
}

void LogWatcher::stop() {
  m_running = false;
  std::println("Stop watching file");
}

void LogWatcher::tail() {
  using namespace std::chrono_literals;
  bool from_end = true;
  auto file = n2i::open(m_path);
  file.seekg(0, std::ios::end);
  auto pos = file.tellg();

  while (m_running) {
    file = n2i::open(m_path);
    file.seekg(pos);
    std::string line;
    while (std::getline(file, line)) {
      m_callback(line);
      if (!file.eof()) {
        pos = file.tellg();
      }
    }
    std::this_thread::sleep_for(1s);
  }
}

} // namespace n2i
