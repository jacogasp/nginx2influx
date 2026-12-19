#include <boost/json/kind.hpp>
#include <boost/json/object.hpp>
#include <httplib.h>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <print>
#include <ranges>
#include <stop_token>
#include <string>
#include <string_view>
#include <thread>
#include <variant>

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

 public:
  explicit Projector(boost::json::object o)
      : m_object{std::move(o)} {};

  Pair operator()(std::string_view key)
  {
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
      if (s.empty()) {
        return Pair{key, std::nullopt};
      }
      return Pair{key, std::format("\"{}\"", s)};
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

std::string prepare_payload(boost::json::object const& o)
{
  auto constexpr measure = "measure";
  auto constexpr ts_key  = "timestamp";
  auto ts{static_cast<int>(o.at(ts_key).get_double())};
  Projector proj{o};
  auto const has_value = [](Pair const& v) { return v.second.has_value(); };
  Formatter formatter{};
  auto transform = std::views::transform(proj) //
                 | std::views::filter(has_value)
                 | std::views::transform(formatter)
                 | std::views::join_with(',');
  std::array tags_keys{"remote_addr", "request"};
  std::array values_keys{"status", "http_user_agent"};
  auto tags   = tags_keys | transform;
  auto values = values_keys | transform;
  return std::format("{:s},{:s} {:s} {:d}", measure, tags, values, ts);
}

} // namespace

namespace n2i {

InfluxDB::InfluxDB(Configuration const& config)
    : m_endpoint{config.influxdb.endpoint}
    , m_token{config.influxdb.token}
    , m_database{config.influxdb.database}
{}

void InfluxDB::start()
{
  using namespace std::chrono_literals;
  m_batch_thread = std::jthread([this](std::stop_token token) {
    while (!token.stop_requested()) {
      if (m_batches.empty()) {
        std::this_thread::sleep_for(1s);
        continue;
      }
      auto const& batch = m_batches.front();
      if (batch.size() == m_batch_size) {
        send_batch(batch);
        m_batches.pop();
      }
      std::this_thread::sleep_for(1s);
    }
  });
}

void InfluxDB::stop()
{
  std::println("Stop influxdb");
  m_batch_thread.request_stop();
}

void InfluxDB::send(std::string const& body)
{
  auto path = std::format("/api/v3/write_lp?db={}", m_database);
  std::println("\nSending '{}'", body);

  httplib::Client client{m_endpoint};
  client.set_bearer_token_auth(m_token);
  auto res = client.Post(path, body, "Content-Type: text/plain");

  if (!res) {
    auto const error = res.error();
    std::println("HTTP error {}", httplib::to_string(error));
    return;
  }

  std::println("Status {}.", res->status);
  std::println("{}", res->body);
}

void InfluxDB::send_batch(Batch const& batch)
{
  std::println("sending batch of {} items ...", m_batch_size);
  auto body = batch | std::views::join_with('\n');
  send(std::format("{:s}", body));
}

void InfluxDB::dispatch(boost::json::object const& o)
{
  auto body = prepare_payload(o);

  if (m_batches.empty()) {
    std::vector<std::string> new_batch;
    new_batch.reserve(m_batch_size);
    new_batch.push_back(std::move(body));
    m_batches.push(std::move(new_batch));
    return;
  }

  auto& batch = m_batches.front();
  std::println("batch size {}", batch.size());
  if (batch.size() < m_batch_size) {
    batch.push_back(std::move(body));
  } else {
    std::vector<std::string> new_batch;
    new_batch.reserve(m_batch_size);
    new_batch.push_back(std::move(body));
    m_batches.push(std::move(new_batch));
  }
}
} // namespace n2i
