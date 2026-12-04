#include <solvers.hpp>

namespace puzzle_2015_01 {

class Instructions {
public:
  Instructions(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    if (not lines.empty()) {
      m_instructions = lines.front();
    }
  }

  int getFloorNumber() const {
    auto floor_number = int{0};
    for (const auto c : m_instructions) {
      if (c == '(') {
        ++floor_number;
      } else if (c == ')') {
        --floor_number;
      }
    }
    return floor_number;
  }

  std::size_t getFirstEnteringBasementInstructionIndex() const {
    auto floor_number = int{0};
    for (auto index = 0u; index < m_instructions.size(); ++index) {
      if (m_instructions[index] == '(') {
        ++floor_number;
      } else if (m_instructions[index] == ')') {
        --floor_number;
      }
      if (floor_number == -1) {
        return index + 1;
      }
    }
    return 0u;
  }

private:
  std::string m_instructions;
};

} // namespace puzzle_2015_01

namespace aoc {

Result solver_2015_01(const std::string &input) {
  const auto instructions = puzzle_2015_01::Instructions(input);
  auto res = Result();
  res.part_one_solution = std::to_string(instructions.getFloorNumber());
  res.part_two_solution = std::to_string(instructions.getFirstEnteringBasementInstructionIndex());
  return res;
}

} // namespace aoc
