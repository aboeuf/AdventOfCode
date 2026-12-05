#include <solvers.hpp>

namespace puzzle_2015_03 {

class Mock {
public:
  Mock(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    m_nb_lines = std::size(lines);
  }

  std::size_t nbLines() const { return m_nb_lines; }

private:
  std::size_t m_nb_lines;
};

} // namespace puzzle_2015_03

namespace aoc {

Result solver_2015_03(const std::string &input) {
  const auto mock = puzzle_2015_03::Mock(input);
  auto res = Result("template implementation");
  res.part_one_solution = std::to_string(mock.nbLines());
  res.part_two_solution = std::to_string(mock.nbLines());
  return res;
}

} // namespace aoc
