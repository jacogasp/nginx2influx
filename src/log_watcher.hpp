#ifndef N2I_LOG_WATCHER_HPP
#define N2I_LOG_WATCHER_HPP

#include <filesystem>
#include <functional>
#include <iosfwd>
#include <thread>

#include "config.hpp"

namespace n2i {

using Path     = std::filesystem::path;
using Callback = std::function<void(std::string_view)>;

class LogWatcher
{
  std::jthread m_thread;
  LogWatcherConfiguration m_config;
  Callback m_callback;

 public:
  LogWatcher(LogWatcherConfiguration const& config, Callback callback)
      : m_config{config}
      , m_callback{std::move(callback)}
  {}

  void start();
  void stop();

 private:
  void tail(std::streampos&);
};

} // namespace n2i

#endif
