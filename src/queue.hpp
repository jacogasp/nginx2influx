#ifndef N2I_QUEUE_HPP
#define N2I_QUEUE_HPP

#include <mutex>
#include <queue>

namespace n2i {

template<class T>
class queue
{
  std::queue<T> m_queue;
  std::mutex m_mutex;

 public:
  [[nodiscard]] auto empty()
  {
    std::unique_lock lock{m_mutex};
    return m_queue.empty();
  }

  [[nodiscard]] auto size()
  {
    return m_queue.size();
  }

  auto& front()
  {
    std::unique_lock lock{m_mutex};
    return m_queue.front();
  }

  auto& back()
  {
    std::unique_lock lock{m_mutex};
    return m_queue.back();
  }

  void push(T const& x)
  {
    std::unique_lock lock{m_mutex};
    m_queue.push(x);
  }

  void pop()
  {
    std::unique_lock lock{m_mutex};
    m_queue.pop();
  }
};

} // namespace n2i

#endif
