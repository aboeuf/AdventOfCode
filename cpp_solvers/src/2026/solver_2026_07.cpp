#include <integer_geometry.hpp>
#include <linear_system.hpp>
#include <solvers.hpp>

#include <format>

namespace puzzle_2026_07 {

using Position = aoc::IPosition;
using Int = typename Position::Int;
using Equation = aoc::LinearEquation<Int>;
using System = aoc::LinearSystem<Int>;

class BackupShovelLocationInstructions {
public:
  BackupShovelLocationInstructions(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    auto system = aoc::LinearSystem<Int>{};
    for (const auto &line : lines) {
      auto x_equation = Equation{};
      auto y_equation = Equation{};
      if (const auto matches =
              aoc::RegExMatches(R"(([A-Z]+) is at (\d+),(\d+))", line, 3)) {
        x_equation.terms[std::format("{}.x", matches[0])] = Int{1};
        x_equation.constant = aoc::toLongLongInt(matches[1]);
        y_equation.terms[std::format("{}.y", matches[0])] = Int{1};
        y_equation.constant = aoc::toLongLongInt(matches[2]);
      } else if (const auto matches = aoc::RegExMatches(
                     R"(([A-Z]+) is (\+|-)(\d+),(\+|-)(\d+) from ([A-Z]+))",
                     line, 6)) {
        x_equation.terms[std::format("{}.x", matches[0])] = Int{1};
        x_equation.terms[std::format("{}.x", matches[5])] = Int{-1};
        x_equation.constant = aoc::toLongLongInt(matches[1] + matches[2]);
        y_equation.terms[std::format("{}.y", matches[0])] = Int{1};
        y_equation.terms[std::format("{}.y", matches[5])] = Int{-1};
        y_equation.constant = aoc::toLongLongInt(matches[3] + matches[4]);
      } else if (const auto matches = aoc::RegExMatches(
                     R"(([A-Z]+) is between ([A-Z]+) and ([A-Z]+))", line,
                     3)) {
        x_equation.terms[std::format("{}.x", matches[0])] = Int{2};
        x_equation.terms[std::format("{}.x", matches[1])] = Int{-1};
        x_equation.terms[std::format("{}.x", matches[2])] = Int{-1};
        x_equation.constant = Int{0};
        y_equation.terms[std::format("{}.y", matches[0])] = Int{2};
        y_equation.terms[std::format("{}.y", matches[1])] = Int{-1};
        y_equation.terms[std::format("{}.y", matches[2])] = Int{-1};
        y_equation.constant = Int{0};
      } else {
        throw std::invalid_argument(
            std::format("cannot parse line \"{}\"", line));
      }
      system.equations.emplace_back(std::move(x_equation));
      system.equations.emplace_back(std::move(y_equation));
    }
    for (const auto &[label, value] : system.solve()) {
      const auto tokens = aoc::split(label, '.');
      if (tokens.size() != 2 or
          (tokens.back() != "x" and tokens.back() != "y")) {
        throw std::runtime_error(
            std::format("invalid solution label \"{}\"", label));
      }
      auto &pos = m_locations.try_emplace(tokens.front()).first->second;
      if (tokens.back() == "x") {
        pos.x = value;
      } else {
        pos.y = value;
      }
    }
  }

  std::string getLocation(const std::string &label) const {
    const auto it = m_locations.find(label);
    if (it == m_locations.cend()) {
      return "UNKNOWN";
    }
    return std::format("{},{}", it->second.x, it->second.y);
  }

private:
  std::map<std::string, Position> m_locations;
};

} // namespace puzzle_2026_07

namespace aoc {

Result solver_2026_07(const std::string &input) {
  const auto instructions =
      puzzle_2026_07::BackupShovelLocationInstructions(input);
  auto res = Result();
  res.part_one_solution = instructions.getLocation("SHOVEL");
  res.part_two_solution = instructions.getLocation("X");
  return res;
}

} // namespace aoc
