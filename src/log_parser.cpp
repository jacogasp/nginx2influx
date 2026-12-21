#include <boost/json.hpp>
#include <spdlog/spdlog.h>
#include <exception>

#include "log_parser.hpp"

namespace n2i {

std::optional<boost::json::object> LogParser::operator()(std::string_view sv)
{
  try {
    auto jv = boost::json::parse(sv);
    return jv.as_object();
  } catch (std::exception const& e) {
    spdlog::error("failed to parse nginx log: {}", e.what());
  }
  return std::nullopt;
}

} // namespace n2i
