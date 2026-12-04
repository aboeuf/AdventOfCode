#include <format>
#include <solvers.hpp>

namespace puzzle_2015_02 {

using Int = unsigned long long int;

class Present {
public:
  Present(const std::string &input) {
    const auto dimensions = aoc::split(input, 'x');
    if (dimensions.size() != 3u) {
      m_error = std::format(
          "cannot parse input \"{}\" into three dimensions (parsed {})", input,
          dimensions.size());
      return;
    }
    for (auto i = 0; i < 3; ++i) {
      try {
        m_dimensions[i] = aoc::toULongLongInt(dimensions.at(i));
      } catch (const std::exception &error) {
        m_error = error.what();
        return;
      }
    }
  }

  Int wrappingPaperArea() const {
    auto smallest_area = std::numeric_limits<Int>::max();
    auto result = Int{0};
    for (auto i = 0; i < 3; ++i) {
      for (auto j = i + 1; j < 3; ++j) {
        const auto area = m_dimensions[i] * m_dimensions[j];
        smallest_area = std::min(smallest_area, area);
        result += 2 * area;
      }
    }
    result += smallest_area;
    return result;
  }

  Int bowLength() const {
    auto smallest_perimeter = std::numeric_limits<Int>::max();
    auto volume = Int{1};
    for (auto i = 0; i < 3; ++i) {
      volume *= m_dimensions[i];
      for (auto j = i + 1; j < 3; ++j) {
        const auto perimeter = 2 * (m_dimensions[i] + m_dimensions[j]);
        smallest_perimeter = std::min(smallest_perimeter, perimeter);
      }
    }
    return smallest_perimeter + volume;
  }

  const std::string &error() const { return m_error; }

private:
  std::array<Int, 3> m_dimensions;
  std::string m_error;
};

class Presents {
public:
  Presents(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    m_presents.reserve(lines.size());
    for (const auto &line : lines) {
      m_presents.emplace_back(line);
      if (not m_presents.back().error().empty()) {
        m_error = m_presents.back().error();
        return;
      }
    }
  }

  Int wrappingPaperArea() const {
    auto sum = Int{0};
    for (const auto &present : m_presents) {
      sum += present.wrappingPaperArea();
    }
    return sum;
  }

  Int bowLength() const {
    auto sum = Int{0};
    for (const auto &present : m_presents) {
      sum += present.bowLength();
    }
    return sum;
  }

  const std::string &error() const { return m_error; }

private:
  std::vector<Present> m_presents;
  std::string m_error;
};

} // namespace puzzle_2015_02

namespace aoc {

Result solver_2015_02(const std::string &input) {
  const auto presents = puzzle_2015_02::Presents(input);
  if (presents.error().empty()) {
    auto res = Result();
    res.part_one_solution = std::to_string(presents.wrappingPaperArea());
    res.part_two_solution = std::to_string(presents.bowLength());
    return res;
  }
  return Result(presents.error());
}

} // namespace aoc
