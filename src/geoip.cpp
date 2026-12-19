#include <spdlog/spdlog.h>
#include <filesystem>
#include <format>
#include <stdexcept>

#include "config.hpp"
#include "geoip.hpp"

namespace n2i {

GeoIP::GeoIP(GeoIPConfiguration const& config)
    : m_config{config}
{
  auto const& db_path  = m_config.db_path;
  auto const db_path_s = db_path.string();

  if (!std::filesystem::exists(db_path)) {
    throw std::runtime_error(
        std::format("geo ip database '{}' does not exist", db_path_s));
  }
  auto status = MMDB_open(db_path.c_str(), 0, &m_db);
  if (status != MMDB_SUCCESS) {
    std::string_view error{MMDB_strerror(status)};
    throw std::runtime_error(std::format(
        "failed to open mmdb at '{}', error: '{}'", db_path_s, error));
  }
  spdlog::info("Successfully opened GeoIP database at '{}'", db_path_s);
}

GeoIP::~GeoIP()
{
  spdlog::info("Close GeoIP database");
  MMDB_close(&m_db);
}

} // namespace n2i
