#include <solvers.hpp>

#include <algorithm>

namespace puzzle_2026_01 {

using Int = unsigned long long int;

class Items {
public:
  Items(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    for (const auto &line : lines) {
      const auto id = aoc::toULongLongInt(line);
      auto [it, inserted] = m_items.insert({id, 1u});
      if (not inserted) {
        ++it->second;
      }
    }
    m_sorted.reserve(m_items.size());
    for (const auto [id, count] : m_items) {
      m_sorted.emplace_back(id, count);
    }
    std::sort(std::begin(m_sorted), std::end(m_sorted),
              [](const auto &lhs, const auto &rhs) {
                return lhs.second > rhs.second;
              });
  }

  Int mostCommons(std::size_t N) const {
    auto res = Int{1};
    for (auto i = 0u; i < N and i < std::size(m_sorted); ++i) {
      res *= m_sorted[i].first;
    }
    return res;
  }

  Int leastCommons(std::size_t N) const {
    auto res = Int{1};
    for (auto i = 0; i < N and i < std::size(m_sorted); ++i) {
      res *= m_sorted[std::size(m_sorted) - 1u - i].first;
    }
    return res;
  }

private:
  std::unordered_map<Int, Int> m_items;
  std::vector<std::pair<Int, Int>> m_sorted;
};

} // namespace puzzle_2026_01

namespace aoc {

Result solver_2026_01(const std::string &input) {
  const auto items = puzzle_2026_01::Items(input);
  auto res = Result();
  res.part_one_solution = std::to_string(items.mostCommons(3));
  res.part_two_solution = std::to_string(items.leastCommons(3));
  return res;
}

} // namespace aoc
