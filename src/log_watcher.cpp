#include <spdlog/spdlog.h>
#include <fstream>
#include <ios>
#include <iosfwd>
#include <string>
#include <thread>

#include "log_watcher.hpp"

namespace n2i {

using File = std::fstream;

File open(Path const& path)
{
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

void LogWatcher::start()
{
  auto const& delay = m_config.watch_delay;
  spdlog::info("Start watching file {} every {} ...", m_config.path.string(),
               std::format("{}", delay));

  bool from_end = true;
  auto file     = n2i::open(m_config.path);
  file.seekg(0, std::ios::end);
  auto pos = file.tellg();

  m_thread = std::jthread([&](std::stop_token token) {
    while (!token.stop_requested()) {
      tail(pos);
      std::this_thread::sleep_for(delay);
    }
  });
}

void LogWatcher::stop()
{
  spdlog::debug("Stop watching log file ...");
  m_thread.request_stop();
}

void LogWatcher::tail(std::streampos& pos)
{
  auto file = n2i::open(m_config.path);
  file.seekg(pos);
  std::string line;
  while (std::getline(file, line)) {
    m_callback(line);
    if (!file.eof()) {
      pos = file.tellg();
    }
  }
}

} // namespace n2i
