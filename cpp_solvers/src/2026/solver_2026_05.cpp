#include <base_conversion.hpp>
#include <solvers.hpp>

#include <format>
#include <functional>
#include <regex>
#include <unordered_set>

namespace puzzle_2026_05 {

using Int = unsigned long long int;

class Button {
public:
  Button(const std::string &input) : m_str{input} {
    if (input == "[bksp]") {
      m_action = [](Int value) {
        auto value_str = std::to_string(value);
        if (value_str.size() < 2u) {
          return Int{0};
        }
        value_str.pop_back();
        return aoc::toULongLongInt(value_str);
      };
      return;
    }
    if (input == "[oct]") {
      m_action = [](Int value) { return aoc::convertFromBase10(value, 8u); };
      return;
    }
    auto captured = std::vector<Int>{};
    const auto matches_pattern = [&input,
                                  &captured](const std::string &pattern,
                                             const std::size_t expected) {
      captured.clear();
      auto regex_pattern = std::regex(pattern);
      auto matches = std::smatch{};
      if (std::regex_match(input, matches, regex_pattern)) {
        captured.reserve(matches.size());
        for (auto i = 1u; i < matches.size(); ++i) {
          captured.emplace_back(aoc::toULongLongInt(matches[i]));
        }
        return captured.size() == expected;
      }
      return false;
    };
    if (matches_pattern(R"(\[(\d+)\])", 1u)) {
      const auto captured_value = captured[0];
      const auto captured_value_str = std::to_string(captured_value);
      m_action = [captured_value, captured_value_str](Int value) {
        if (value == 0u) {
          return captured_value;
        }
        return aoc::toULongLongInt(std::to_string(value) + captured_value_str);
      };
      return;
    }
    if (matches_pattern(R"(\[\*(\d+)\])", 1u)) {
      const auto captured_value = captured[0];
      m_action = [captured_value](Int value) { return value * captured_value; };
      return;
    }
    if (matches_pattern(R"(\[/(\d+)\])", 1u)) {
      const auto captured_value = captured[0];
      m_action = [captured_value](Int value) { return value / captured_value; };
      return;
    }
    if (matches_pattern(R"(\[(\d+)->(\d+)\])", 2u)) {
      if (captured[0] == captured[1]) {
        m_action = [](Int value) { return value; };
        return;
      }
      const auto src = std::to_string(captured[0]);
      const auto dest = std::to_string(captured[1]);
      m_action = [src, dest](Int value) {
        auto value_str = std::to_string(value);
        auto pos = value_str.find_first_of(src);
        while (pos != std::string::npos) {
          value_str.replace(pos, std::size(src), dest);
          pos = value_str.find_first_of(src);
        }
        return aoc::toULongLongInt(value_str);
      };
      return;
    }
    throw std::invalid_argument(
        std::format("unrecognized button text \"{}\"", input));
  }

  Int press(Int value) const { return m_action(value); }

  const std::string str() const { return m_str; }

private:
  std::function<Int(Int)> m_action;
  std::string m_str;
};

struct Node {
  Int value;
  std::size_t depth;
};

class FancyMicrowave {
public:
  FancyMicrowave(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    if (std::size(lines) != 1u) {
      throw std::invalid_argument(
          std::format("puzzle input should have exaclty one line (got {})",
                      std::size(lines)));
    }
    const auto buttons_texts = aoc::split(lines.front(), ' ');
    m_buttons.reserve(std::size(buttons_texts));
    for (const auto &button_text : buttons_texts) {
      m_buttons.emplace_back(button_text);
    }
  }

  Int dfs(const std::optional<std::size_t> &max_depth = {}) const {
    auto sum = Int{0};
    auto values = std::unordered_set<Int>{};
    auto queue = std::deque<Node>{};
    queue.emplace_back(0u, 0u);
    while (not queue.empty()) {
      const auto top = queue.front();
      queue.pop_front();
      if (not values.insert(top.value).second) {
        continue;
      }
      sum += top.value;
      if (max_depth.has_value() and top.depth >= *max_depth) {
        continue;
      }
      for (const auto &button : m_buttons) {
        const auto next_value = button.press(top.value);
        if (std::to_string(next_value).size() > 4u) {
          continue;
        }
        queue.emplace_back(next_value, top.depth + 1u);
      }
    }
    return sum;
  }

private:
  std::vector<Button> m_buttons;
};

} // namespace puzzle_2026_05

namespace aoc {

Result solver_2026_05(const std::string &input) {
  const auto microwave = puzzle_2026_05::FancyMicrowave(input);
  auto res = Result();
  res.part_one_solution = std::to_string(microwave.dfs(3));
  res.part_two_solution = std::to_string(microwave.dfs());
  return res;
}

} // namespace aoc
