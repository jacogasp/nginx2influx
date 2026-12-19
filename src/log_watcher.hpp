#ifndef N2I_LOG_WATCHER_HPP
#define N2I_LOG_WATCHER_HPP

#include <filesystem>
#include <functional>
#include <iosfwd>
#include <thread>

#include "types.hpp"

namespace n2i {

using Path     = std::filesystem::path;
using Callback = std::function<void(std::string_view)>;

class LogWatcher
{
  std::jthread m_thread;
  Path m_path;
  Callback m_callback;

 public:
  LogWatcher(Path const& path, Callback callback)
      : m_path{path}
      , m_callback{std::move(callback)}
  {}

  void start();
  void stop();

 private:
  void tail(std::streampos&);
};

} // namespace n2i

#endif
