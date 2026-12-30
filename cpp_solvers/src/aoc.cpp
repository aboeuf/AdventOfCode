#include <aoc.hpp>

namespace aoc {

const auto solvers = std::unordered_map<int, std::unordered_map<int, Solver>>{
    {2015,
     {{1, solver_2015_01},
      {2, solver_2015_02},
      {3, solver_2015_03},
      {4, solver_2015_04},
      {5, solver_2015_05},
      {6, solver_2015_06}}},
    {2025,
     {{1, solver_2025_01},
      {2, solver_2025_02},
      {3, solver_2025_03},
      {4, solver_2025_04},
      {5, solver_2025_05},
      {6, solver_2025_06},
      {8, solver_2025_08}}},
    {2026,
     {{1, solver_2026_01},
      {2, solver_2026_02},
      {3, solver_2026_03},
      {4, solver_2026_04},
      {5, solver_2026_05},
      {6, solver_2026_06},
      {7, solver_2026_07},
      {8, solver_2026_08},
      {9, solver_2026_09},
      {10, solver_2026_10},
      {11, solver_2026_11}}}};

bool hasSolver(int year, int day) {
  const auto year_it = solvers.find(year);
  if (year_it == solvers.cend()) {
    return false;
  }
  return year_it->second.find(day) != year_it->second.cend();
}

Result solve(int year, int day, const std::string &input) {
  const auto year_it = solvers.find(year);
  if (year_it == solvers.cend()) {
    return Result("cannot find solvers for year " + toString(year));
  }
  const auto day_it = year_it->second.find(day);
  if (day_it == year_it->second.cend()) {
    return Result("cannot find solver for year " + toString(year) +
                  " and day " + toString(day));
  }
  return day_it->second(input);
}

} // namespace aoc
