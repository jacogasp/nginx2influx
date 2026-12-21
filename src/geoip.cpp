#include <boost/json.hpp>
#include <boost/json/object.hpp>
#include <boost/json/serialize.hpp>
#include <boost/json/value.hpp>
#include <spdlog/spdlog.h>
#include <algorithm>
#include <filesystem>
#include <format>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "config.hpp"
#include "geoip.hpp"

namespace {

inline MMDB_lookup_result_s lookup_string(MMDB_s const& mmdb,
                                          std::string_view ip_addr)
{
  int gai_error, mmdb_error;
  auto result =
      MMDB_lookup_string(&mmdb, ip_addr.data(), &gai_error, &mmdb_error);

  if (gai_error != 0) {
    spdlog::error("getaddrinfo ip '{}', error: '{}'", ip_addr,
                  gai_strerror(gai_error));
    return result;
  }

  if (mmdb_error != MMDB_SUCCESS) {
    spdlog::error("error from libmaxminddb: '{}'", MMDB_strerror(mmdb_error));
    return result;
  }

  return result;
}

inline std::optional<n2i::GeoIP::variant>
get_value(MMDB_lookup_result_s& result, std::vector<std::string> const& path)
{
  assert(result.found_entry);
  auto c_path = path
              | std::views::transform([](auto const& s) { return s.c_str(); })
              | std::ranges::to<std::vector<char const*>>();
  c_path.push_back(nullptr);

  MMDB_entry_data_s data{};
  auto status = MMDB_aget_value(&result.entry, &data, c_path.data());

  if (status == MMDB_LOOKUP_PATH_DOES_NOT_MATCH_DATA_ERROR) {
    spdlog::warn("libmaxminddb: {}", MMDB_strerror(status));
    return std::nullopt;
  }
  if (status != MMDB_SUCCESS) {
    spdlog::error("libmaxminddb: {}", MMDB_strerror(status));
    return std::nullopt;
  }
  if (!data.has_data) {
    spdlog::error("libmaxminddb: patch matched but no data retrieved");
  }

  if (status == MMDB_SUCCESS && data.has_data) {
    switch (data.type) {
    case MMDB_DATA_TYPE_UTF8_STRING:
      return std::string{data.utf8_string, data.data_size};
    case MMDB_DATA_TYPE_DOUBLE:
      return data.double_value;
    default:
      spdlog::error("MMDB_DATA_TYPE '{}' not supported", data.type);
      return std::nullopt;
    }
  }

  spdlog::error("libmaxminddb: {}", MMDB_strerror(status));
  return std::nullopt;
}

} // namespace

namespace n2i {

class VariantToJSON
{
  boost::json::object& m_object;

 public:
  explicit VariantToJSON(boost::json::object& obj)
      : m_object{obj}
  {}

  boost::json::object& operator()(std::string_view key,
                                  std::optional<GeoIP::variant> opt_variant)
  {
    if (opt_variant) {
      std::visit([&](auto&& v) { m_object[key] = v; }, opt_variant.value());
    } else {
      spdlog::warn("variant for key '{}' has empty value", key);
    }
    return m_object;
  }
};

GeoIP::GeoIP(GeoIPConfiguration const& config)
    : m_config{config}
{
  auto const& db_path  = m_config.db_path;
  auto const db_path_s = db_path.string();

  if (!std::filesystem::exists(db_path)) {
    throw std::runtime_error(
        std::format("geo ip mmdb database '{}' does not exist", db_path_s));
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

boost::json::object GeoIP::query_ip(std::string_view ip_addr) const
{
  boost::json::object obj;
  obj["remote_addr"] = ip_addr;

  auto result = lookup_string(m_db, ip_addr);

  if (!result.found_entry) {
    spdlog::debug("geo ip entry for '{}' not found", ip_addr);
    return obj;
  }

  VariantToJSON to_json{obj};

  auto const to_string = [](auto&& seq) {
    return std::string{seq.begin(), seq.end()};
  };

  std::ranges::for_each(m_config.paths, [&](auto&& el) {
    auto const& key  = el.first;
    auto const& path = el.second;
    auto const args  = path | std::views::split(' ')
                    | std::views::transform(to_string)
                    | std::ranges::to<std::vector<std::string>>();
    to_json(key, get_value(result, args));
  });

  spdlog::debug("geo ip info: {}", boost::json::serialize(obj));
  return obj;
}

GeoIPConfiguration const& GeoIP::config() const
{
  return m_config;
}

} // namespace n2i
