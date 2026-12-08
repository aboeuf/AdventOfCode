#include <solvers.hpp>

namespace puzzle_2026_08 {

using Int = unsigned long long int;

inline Int isqrt(const Int n) {
  if (n < 2) {
    return n;
  }
  auto low = Int{1};
  auto high = n / 2;
  auto res = Int{1};
  while (low <= high) {
    const auto mid = low + (high - low) / 2;
    if (mid <= n / mid) {
      res = mid;
      low = mid + 1;
    } else {
      high = mid - 1;
    }
  }
  return res;
}

class PassPasswordWordGenerator {
public:
  PassPasswordWordGenerator(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    if (lines.size() != 3) {
      throw std::invalid_argument(std::format(
          "cannot parse input: got {} lines instead of the expected 3",
          lines.size()));
    }
    if (const auto matches = aoc::RegExMatches(R"(Seed: (.+))", lines[0], 1)) {
      m_seed = matches[0];
      m_seed_length = static_cast<Int>(m_seed.size());
    } else {
      throw std::invalid_argument(
          std::format("cannot parse first line {}", lines[0]));
    }
    if (const auto matches =
            aoc::RegExMatches(R"(Password start: (\d+))", lines[1], 1)) {
      m_start = aoc::toULongLongInt(matches[0]);
    } else {
      throw std::invalid_argument(
          std::format("cannot parse second line {}", lines[1]));
    }
    if (const auto matches =
            aoc::RegExMatches(R"(Password length: (\d+))", lines[2], 1)) {
      m_length = aoc::toULongLongInt(matches[0]);
    } else {
      throw std::invalid_argument(
          std::format("cannot parse second line {}", lines[2]));
    }
  }

  std::string operator()(const Int start = 0) const {
    auto pass_password_word = std::string{};
    pass_password_word.reserve(m_length);
    for (auto i = m_start + start - 1; i + 1 < m_start + start + m_length; ++i) {
      pass_password_word.push_back(getChar(i));
    }
    return pass_password_word;
  }

private:
  Int getIndex(const Int i) const {
    if (i < m_seed_length) {
      return i;
    }
    const auto it = m_map.find(i);
    if (it != m_map.cend()) {
      return it->second;
    }
    const auto u = (isqrt(8 * (i - m_seed_length) + 7) - 1) / 2;
    const auto v = m_seed_length + (u + 2) * (u + 1) / 2 - 1;
    const auto index = getIndex(u + v - i);
    m_map[i] = index;
    return index;
  }

  char getChar(const Int i) const { return m_seed[getIndex(i)]; }

  std::string m_seed;
  Int m_seed_length;
  Int m_start;
  Int m_length;

  mutable std::unordered_map<Int, Int> m_map;
};

} // namespace puzzle_2026_08

namespace aoc {

Result solver_2026_08(const std::string &input) {
  const auto generator = puzzle_2026_08::PassPasswordWordGenerator(input);
  auto res = Result();
  res.part_one_solution = generator();
  res.part_two_solution = generator(100000000000000);
  return res;
}

} // namespace aoc
