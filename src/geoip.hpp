#ifndef N2I_GEOIP_HPP
#define N2I_GEOIP_HPP

#include <boost/json/object.hpp>
#include <maxminddb.h>

#include "config.hpp"

namespace n2i {

class GeoIP
{
  GeoIPConfiguration m_config;
  MMDB_s m_db;

 public:
  using variant = std::variant<double, std::string>;
  explicit GeoIP(GeoIPConfiguration const&);
  ~GeoIP();

  boost::json::object query_ip(std::string_view ip_addr) const;
  GeoIPConfiguration const& config() const;
};

} // namespace n2i

#endif
