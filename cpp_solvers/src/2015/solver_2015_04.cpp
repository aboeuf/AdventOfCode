#include <solvers.hpp>

#include <format>

namespace puzzle_2015_04 {

using Int = unsigned long long int;

class BruteForceSolver {
public:
  BruteForceSolver(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    if (lines.size() != 1) {
      throw std::invalid_argument(
          std::format("number of lines should be one (got {})", lines.size()));
    }
    m_key = lines.front();
  }

  Int operator()(const std::size_t nb_zeros) {
    const auto it = m_solutions.find(nb_zeros);
    if (it != std::end(m_solutions)) {
      return it->second;
    }
    for (;;) {
      ++m_last_tested;
      const auto hash =
          aoc::computeMD5(std::format("{}{}", m_key, m_last_tested));
      auto nb_leading_zeros = 0u;
      for (; nb_leading_zeros < hash.size() and hash[nb_leading_zeros] == '0';
           ++nb_leading_zeros) {
      }
      if (m_solutions.try_emplace(nb_leading_zeros, m_last_tested).second and
          nb_leading_zeros == nb_zeros) {
        return m_last_tested;
      }
    }
  }

private:
  std::string m_key;
  Int m_last_tested{0};
  std::unordered_map<std::size_t, Int> m_solutions;
};

} // namespace puzzle_2015_04

namespace aoc {

Result solver_2015_04(const std::string &input) {
  auto solver = puzzle_2015_04::BruteForceSolver{input};
  auto res = Result();
  res.part_one_solution = std::to_string(solver(5));
  res.part_two_solution = std::to_string(solver(6));
  return res;
}

} // namespace aoc
