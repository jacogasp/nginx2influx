#ifndef N2I_GEOIP_HPP
#define N2I_GEOIP_HPP

#include <maxminddb.h>

#include "config.hpp"

namespace n2i {

class GeoIP
{
  GeoIPConfiguration m_config;
  MMDB_s m_db;

 public:
  explicit GeoIP(GeoIPConfiguration const&);
  ~GeoIP();
};

} // namespace n2i

#endif
