#ifndef N2I_GEOIP_HPP
#define N2I_GEOIP_HPP

#include <maxminddb.h>

#include "config.hpp"

namespace n2i {

class GeoIP
{
  GeoIPConfiguration m_config;

 public:
  explicit GeoIP(GeoIPConfiguration const&);
};

} // namespace n2i

#endif
