#ifndef N2I_LOG_PARSER_HPP
#define N2I_LOG_PARSER_HPP

#include <boost/json/object.hpp>
#include <string_view>

namespace n2i {

class LogParser {
public:
  boost::json::object operator()(std::string_view);
};

} // namespace n2i

#endif
