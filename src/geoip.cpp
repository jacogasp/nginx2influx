#include <spdlog/spdlog.h>

#include "config.hpp"
#include "geoip.hpp"

namespace n2i {

GeoIP::GeoIP(GeoIPConfiguration const& config)
    : m_config{config}
{
  spdlog::info("Opening GeoIP 2 database {} ...", m_config.db_path.string());
}

} // namespace n2i
