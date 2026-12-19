#include <boost/json.hpp>

#include "log_parser.hpp"

namespace n2i {

boost::json::object LogParser::operator()(std::string_view sv) {
  auto jv = boost::json::parse(sv);
  return jv.as_object();
}

} // namespace n2i
