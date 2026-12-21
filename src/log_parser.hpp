#ifndef N2I_LOG_PARSER_HPP
#define N2I_LOG_PARSER_HPP

#include <boost/json/object.hpp>
#include <optional>
#include <string_view>

namespace n2i {

class LogParser
{
 public:
  std::optional<boost::json::object> operator()(std::string_view);
};

} // namespace n2i

#endif
