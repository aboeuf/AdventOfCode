#include <solvers.hpp>

#include <exception>
#include <limits>
#include <utility>

#include <boost/icl/interval_set.hpp>

namespace puzzle_2026_11 {

using Int = long long int;
using UInt = unsigned long long int;

using Set = boost::icl::interval_set<Int>;
using Interval = Set::interval_type;

class Instruction {
public:
  Instruction(const std::string &instruction) {
    const auto throw_ = [&instruction](const std::string reason) {
      throw std::invalid_argument(
          std::format("invalid instruction \"{}\" ({})", instruction, reason));
    };

    const auto tokens = aoc::split(instruction, ' ');

    if (tokens.size() != 5u and tokens.size() != 9u) {
      throw_(std::format("bad number of tokens {} (expected either 5 or 9)",
                         tokens.size()));
    }

    if (tokens[0] != "acc" or tokens[1] != "=") {
      throw_("should start with \"acc = \"");
    }

    const auto read_int = [&throw_, &tokens](std::size_t index) {
      auto value = Int{};
      try {
        value = aoc::toLongLongInt(tokens.at(index));
      } catch (const std::exception &exc) {
        throw_(exc.what());
      }
      return value;
    };

    if (tokens[2] == "acc" and tokens[3] == "+") {
      const auto operand = read_int(4);
      m_forward_operation = [operand](Int &value) { value += operand; };
      m_backward_operation = [operand](Set &set) {
        auto predecessors = Set{};
        for (const auto &interval : set) {
          predecessors.add(Interval::closed(
              subtract(boost::icl::first(interval), operand),
              subtract(boost::icl::last(interval), operand)));
        }
        set = std::move(predecessors);
      };
    } else if (tokens[3] == "-" and tokens[4] == "acc") {
      const auto operand = read_int(2);
      m_forward_operation = [operand](Int &value) { value = operand - value; };
      m_backward_operation = [operand](Set &set) {
        auto predecessors = Set{};
        for (const auto &interval : set) {
          predecessors.add(Interval::closed(
              subtract(operand, boost::icl::last(interval)),
              subtract(operand, boost::icl::first(interval))));
        }
        set = std::move(predecessors);
      };
    } else {
      throw_("bad operation");
    }

    if (tokens.size() == 5u) {
      m_condition = [](const Int &) { return true; };
      return;
    }

    if (tokens[5] != "if" or tokens[6] != "acc" or
        (tokens[7] != "<" and tokens[7] != ">")) {
      throw_("bad condition");
    }

    const auto operand = read_int(8);

    auto domain = Set{};
    if (tokens[7] == "<") {
      domain.add(Interval::right_open(std::numeric_limits<Int>::min(), operand));
      m_condition = [operand](const Int &value) { return value < operand; };
    } else {
      domain.add(Interval::left_open(operand, std::numeric_limits<Int>::max()));
      m_condition = [operand](const Int &value) { return operand < value; };
    }

    m_backward_operation =
        [inverse = std::move(m_backward_operation), domain = std::move(domain)](
            Set &set) {
          auto skipped = set;
          skipped -= domain;
          inverse(set);
          set &= domain;
          set += skipped;
        };
  }

  void forward(Int &value) const {
    if (m_condition(value)) {
      m_forward_operation(value);
    }
  }

  void backward(Set &set) const { m_backward_operation(set); }

private:
  static Int subtract(const Int lhs, const Int rhs) {
    if ((rhs > 0 and lhs < std::numeric_limits<Int>::min() + rhs) or
        (rhs < 0 and lhs > std::numeric_limits<Int>::max() + rhs)) {
      throw std::overflow_error("backward interval endpoint exceeds integer range");
    }
    return lhs - rhs;
  }

  std::function<bool(const Int &)> m_condition;
  std::function<void(Int &)> m_forward_operation;
  std::function<void(Set &)> m_backward_operation;
};

class Program {
public:
  Program(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    m_instructions.reserve(lines.size());
    for (const auto &line : lines) {
      m_instructions.emplace_back(line);
    }
  }

  Int runForward(Int value) const {
    for (const auto &instruction : m_instructions) {
      instruction.forward(value);
    }
    return value;
  }

  UInt runBackward(Int value) const {
    auto set = Set{};
    set.add(Interval::closed(value, value));
    for (auto it = m_instructions.crbegin(); it != m_instructions.crend(); ++it) {
      it->backward(set);
    }
    auto result = UInt{0};
    for (const auto &interval : set) {
      const auto span = static_cast<UInt>(boost::icl::last(interval)) -
                        static_cast<UInt>(boost::icl::first(interval));
      if (span == std::numeric_limits<UInt>::max() or
          result > std::numeric_limits<UInt>::max() - (span + 1)) {
        throw std::overflow_error("candidate count exceeds integer range");
      }
      result += span + 1;
    }
    return result;
  }

private:
  std::vector<Instruction> m_instructions;
};

} // namespace puzzle_2026_11

namespace aoc {

Result solver_2026_11(const std::string &input) {
  const auto program = puzzle_2026_11::Program(input);
  auto res = Result();
  res.part_one_solution = std::to_string(program.runForward(2026));
  res.part_two_solution = std::to_string(program.runBackward(2026));
  return res;
}

} // namespace aoc
