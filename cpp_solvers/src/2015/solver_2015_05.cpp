#include <solvers.hpp>

#include <unordered_set>

namespace puzzle_2015_05 {

const auto vowels = std::unordered_set<char>{'a', 'e', 'i', 'o', 'u'};

inline bool isAVowel(const char c) {
  return vowels.find(c) != std::cend(vowels);
}

const auto forbiden_pairs_part_one = std::unordered_map<char, char>{
    {'a', 'b'}, {'c', 'd'}, {'p', 'q'}, {'x', 'y'}};

inline bool isNicePartOne(const std::string &str) {
  if (str.empty()) {
    return false;
  }
  auto nb_vowels = isAVowel(str.front()) ? 1u : 0u;
  auto has_double_letter = false;
  for (auto i = 1u; i < str.size(); ++i) {
    auto it = forbiden_pairs_part_one.find(str[i - 1]);
    if (it != std::cend(forbiden_pairs_part_one) and it->second == str[i]) {
      return false;
    }
    if (str[i - 1] == str[i]) {
      has_double_letter = true;
    }
    if (isAVowel(str[i])) {
      ++nb_vowels;
    }
  }
  return has_double_letter and nb_vowels >= 3u;
}

inline bool isNicePartTwo(const std::string &str) {
  if (str.size() < 5u) {
    return false;
  }
  auto couples = std::unordered_map<std::string, std::size_t>{};
  couples.try_emplace(str.substr(0, 2));
  auto has_pair_of_couples = false;
  auto has_repeat = false;
  for (auto i = 1u; i + 1 < str.size(); ++i) {
    const auto pos = couples.try_emplace(str.substr(i, 2), i).first->second;
    if (not has_pair_of_couples and pos != i - 1 and pos != i) {
      has_pair_of_couples = true;
      if (has_repeat) {
        return true;
      }
    }
    if (not has_repeat and str[i - 1] == str[i + 1]) {
      has_repeat = true;
      if (has_pair_of_couples) {
        return true;
      }
    }
  }
  return false;
}

class NaughtyList {
public:
  NaughtyList(const std::string &input) { m_lines = aoc::splitLines(input); }

  std::size_t nbNicePartOne() const {
    auto nb_nice = 0u;
    for (const auto &line : m_lines) {
      if (isNicePartOne(line)) {
        ++nb_nice;
      }
    }
    return nb_nice;
  }

  std::size_t nbNicePartTwo() const {
    auto nb_nice = 0u;
    for (const auto &line : m_lines) {
      if (isNicePartTwo(line)) {
        ++nb_nice;
      }
    }
    return nb_nice;
  }

private:
  std::deque<std::string> m_lines;
};

} // namespace puzzle_2015_05

namespace aoc {

Result solver_2015_05(const std::string &input) {
  const auto list = puzzle_2015_05::NaughtyList(input);
  auto res = Result();
  res.part_one_solution = std::to_string(list.nbNicePartOne());
  res.part_two_solution = std::to_string(list.nbNicePartTwo());
  return res;
}

} // namespace aoc
