#include <solvers.hpp>

namespace puzzle_2026_02 {

using Int = unsigned long long int;

const auto waypoints = std::unordered_map<char, Int>{
    {'r', 0},
    {'o', 1},
    {'y', 2},
    {'g', 3},
    {'b', 4},
    {'v', 5}
};

Int getDistance(const char from, const char to) {
    const auto index_from = waypoints.at(from);
    const auto index_to = waypoints.at(to);
    if (index_from < index_to) {
        return index_to - index_from;
    }
    const auto diff  = index_from - index_to;
    return static_cast<Int>(waypoints.size()) - diff;
}

class Program {
public:
  Program(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    m_program = lines.front();
  }

  Int apply() const {
      auto distance = Int{0};
      auto prev = 'r';
      for (auto i = 0u; i < std::size(m_program); ++i) {
          distance += getDistance(prev, m_program[i]);
          prev = m_program[i];
      }
      return distance;
  }

  Int applyModified() const {
      auto commands = std::unordered_map<char, Int>{
          {'r', 0},
          {'o', 0},
          {'y', 0},
          {'g', 0},
          {'b', 0},
          {'v', 0}
      };
      for (const auto c : m_program) {
          ++commands[c];
      }
      auto distance = Int{0};
      auto prev = 'r';
      for (auto i = 0u; i < std::size(m_program); ++i) {
          auto best_command = 'x';
          auto max_distance = Int{0};
          for (auto [command, count] : commands) {
              if (count == 0) {
                  continue;
              }
              const auto distance = getDistance(prev, command);
              if (distance > max_distance) {
                  best_command = command;
                  max_distance = distance;
              }
          }
          if (best_command == 'x' or commands.at(best_command) == 0) {
              return 0;
          }
          prev = best_command;
          --commands[prev];
          distance += max_distance;
      }
      return distance;
  }

private:
  std::string m_program;
};

} // namespace puzzle_2026_01

namespace aoc {

Result solver_2026_02(const std::string &input) {
  const auto program = puzzle_2026_02::Program(input);
  auto res = Result();
  res.part_one_solution = std::to_string(program.apply());
  res.part_two_solution = std::to_string(program.applyModified());
  return res;
}

} // namespace aoc
