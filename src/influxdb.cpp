#include <boost/json/kind.hpp>
#include <boost/json/object.hpp>
#include <boost/json/serialize.hpp>
#include <httplib.h>
#include <spdlog/spdlog.h>
#include <array>
#include <cassert>
#include <cstdint>
#include <mutex>
#include <optional>
#include <ranges>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <variant>

#include "config.hpp"
#include "influxdb.hpp"

namespace {

using Variant = std::variant<std::int64_t, std::uint64_t, double, std::string>;
using Pair    = std::pair<std::string, std::optional<Variant>>;

inline std::string escape_string(std::string const& value)
{
  static std::regex const special(R"([\\ ,=])");
  return std::regex_replace(value, special, R"(\$&)");
}

class Projector
{
  boost::json::object m_object;
  bool m_quote_strings;

 public:
  Projector(boost::json::object o, bool quote_strings)
      : m_object{std::move(o)}
      , m_quote_strings{quote_strings}
  {}

  Pair operator()(std::string_view key)
  {
    if (!m_object.contains(key)) {
      return Pair{key, std::nullopt};
    }

    auto const value = m_object.at(key);
    switch (value.kind()) {
    case boost::json::kind::bool_:
      return Pair{key, value.get_bool() ? "true" : "false"};
    case boost::json::kind::int64:
      return Pair{key, value.get_int64()};
    case boost::json::kind::uint64:
      return Pair{key, value.get_uint64()};
    case boost::json::kind::double_:
      return Pair{key, value.get_double()};
    case boost::json::kind::string: {
      auto s{escape_string(std::string{value.get_string()})};
      if (m_quote_strings) {
        s = std::format("\"{}\"", s);
      }
      if (s.empty()) {
        return Pair{key, std::nullopt};
      }
      return Pair{key, s};
    }
    default:
      return Pair{key, std::nullopt};
    }
  }
};

class Formatter
{
 public:
  std::string operator()(Pair const& p)
  {
    auto const& key    = p.first;
    auto v             = *p.second;
    auto const visitor = [&key](auto& t) {
      return std::format("{}={}", key, t);
    };
    return std::visit(visitor, v);
  }
};

} // namespace

namespace n2i {

InfluxDB::InfluxDB(InfluxDBConfiguration const& config)
    : m_config{config}
{
  if (config.version == 2) {
    auto const& p = InfluxDB::s_write_paths[0];
    m_path        = std::format(p, config.organization, config.database);
  }
  if (config.version == 3) {
    auto const& p = InfluxDB::s_write_paths[1];
    m_path        = std::format(p, config.database);
  }
}

void InfluxDB::start()
{
  m_batch_thread = std::jthread([this](std::stop_token token) {
    auto const delay_s = std::format("{}", m_config.schedule_delay);
    spdlog::info("Scheduling batches with {} delay, max batch size: {}, max "
                 "queue size: {} ...",
                 delay_s, m_config.max_batch_size,
                 m_config.max_batch_queue_size);
    auto const tags =
        m_config.tags | std::views::join_with(std::string_view{", "});
    auto const values =
        m_config.values | std::views::join_with(std::string_view{", "});
    std::string tags_s{tags.begin(), tags.end()};
    std::string values_s{values.begin(), values.end()};
    spdlog::debug("Influxdb tags: '[{}]', values: '[{}]'", tags_s, values_s);
    process_queue(token);
  });
}

void InfluxDB::stop()
{
  spdlog::debug("Stop influxdb ...");
  m_batch_thread.request_stop();
  flush();
}

std::string InfluxDB::make_measurement(boost::json::object const& o) const
{
  auto constexpr ts_key = "timestamp";
  auto ts{static_cast<long long>(o.at(ts_key).get_double() * 1E9)}; // ns
  Projector tags_projector{o, false};
  Projector values_projector{o, true};
  auto const has_value = [](Pair const& v) { return v.second.has_value(); };
  Formatter formatter{};

  auto make_transform = [&](auto&& projector) {
    return std::views::transform(projector)      //
         | std::views::filter(has_value)         //
         | std::views::transform(formatter)      //
         | std::views::join_with(',')            //
         | std::ranges::to<std::vector<char>>(); //
  };

  auto tags   = m_config.tags | make_transform(tags_projector);
  auto values = m_config.values | make_transform(values_projector);
  std::string_view tags_s{tags.begin(), tags.end()};
  std::string_view values_s{values.begin(), values.end()};
  auto const& measurement = m_config.measurement_name;
  return std::format("{:s},{:s} {:s} {:d}", measurement, tags_s, values_s, ts);
}

void InfluxDB::process_queue(std::stop_token token)
{
  auto const& schedule_delay = m_config.schedule_delay;
  while (!token.stop_requested()) {
    spdlog::debug("process batch queue, size: {}", m_batch_queue.size());
    if (m_batch_queue.empty()) {
      std::this_thread::sleep_for(schedule_delay);
      continue;
    }
    auto const& batch = m_batch_queue.front();
    if (send_batch(batch)) {
      m_batch_queue.pop();
    }
    std::unique_lock lock{m_wait_mutex};
    m_wake.wait_for(lock, token, schedule_delay, [] { return false; });
  }
}

bool InfluxDB::send(std::string const& body)
{
  httplib::Client client{m_config.endpoint};
  client.set_bearer_token_auth(m_config.token);
  auto res = client.Post(m_path, body, "Content-Type: text/plain");
  spdlog::debug("Writing to {}{}, body size {} bytes\n{}", m_config.endpoint,
                m_path, body.size() * sizeof(char), body);
  if (!res) {
    auto const error = res.error();
    spdlog::error("HTTP error: {}", httplib::to_string(error));
    return false;
  }

  if (res->status >= 300) {
    spdlog::error("failed to send data to influx, status: {}, error: {}",
                  res->status, res->body);
    return false;
  }
  spdlog::debug("status {}", res->status);
  spdlog::debug("{}", res->body);
  return true;
}

bool InfluxDB::send_batch(Batch const& batch)
{
  auto view = batch                                 //
            | std::views::join_with('\n')           //
            | std::ranges::to<std::vector<char>>(); //
  std::string body{view.begin(), view.end()};
  spdlog::info("Send batch of {} elements, body size: {} bytes, queue size: {}",
               batch.size(), body.size() * sizeof(char),
               m_batch_queue.size() - 1);
  return send(std::format("{:s}", body));
}

void InfluxDB::flush()
{
  spdlog::info("Flushing queue ...");
  while (!m_batch_queue.empty()) {
    send_batch(m_batch_queue.front());
    m_batch_queue.pop();
  }
}

void InfluxDB::dispatch(boost::json::object const& o)
{
  spdlog::debug("{}", boost::json::serialize(o));
  auto const body            = make_measurement(o);
  auto const& max_batch_size = m_config.max_batch_size;

  if (m_batch_queue.empty()) {
    std::vector<std::string> new_batch;
    new_batch.reserve(max_batch_size);
    new_batch.push_back(std::move(body));
    m_batch_queue.push(std::move(new_batch));
    return;
  }

  auto& batch = m_batch_queue.front();
  if (batch.size() < max_batch_size) {
    batch.push_back(std::move(body));
    return;
  }

  if (m_batch_queue.size() >= m_config.max_batch_queue_size) {
    spdlog::warn("Batch queue is full, drop message");
    return;
  }

  std::vector<std::string> new_batch;
  new_batch.reserve(max_batch_size);
  new_batch.push_back(std::move(body));
  m_batch_queue.push(std::move(new_batch));
}

} // namespace n2i
