#include <solvers.hpp>

namespace puzzle_2026_04 {

class Barcode {
public:
  Barcode(const std::string &code) : m_code{code} {}

  std::size_t minNumberOfPrinterInstructions() const {
    for (auto nb_instructions = std::size_t{1}; nb_instructions < m_code.size();
         ++nb_instructions) {
      if (isPrintableWith(nb_instructions)) {
        return nb_instructions;
      }
    }
    return m_code.size();
  }

  const std::string &str() const { return m_code; }

private:
  bool isPrintableWith(const std::size_t nb_instructions) const {

    const auto nb_substrings = m_code.size() % nb_instructions == 0
                                   ? m_code.size() / nb_instructions
                                   : m_code.size() / nb_instructions + 1;

    const auto assign_index = [this, nb_instructions, nb_substrings](
                                  std::size_t &index,
                                  const std::size_t sub_string_index,
                                  const std::size_t index_in_substring) {
      index = sub_string_index * nb_instructions + index_in_substring;
      return sub_string_index < nb_substrings and index < m_code.size();
    };

    auto copy = m_code;
    auto first_index = std::size_t{0};
    auto second_index = std::size_t{0};

    for (auto i = 0u; i < nb_instructions; ++i) {
      for (auto j = 0u; assign_index(first_index, j, i); ++j) {
        for (auto k = j + 1; assign_index(second_index, k, i); ++k) {
          if (copy[first_index] != copy[second_index]) {
            if (copy[first_index] == '?') {
              copy[first_index] = copy[second_index];
            } else if (copy[second_index] == '?') {
              copy[second_index] = copy[first_index];
            } else {
              return false;
            }
          }
        }
      }
    }
    return true;
  }

  std::string m_code;
};

class Barcodes {
public:
  Barcodes(const std::string &input) {
    const auto lines = aoc::splitLines(input);
    m_codes.reserve(lines.size());
    for (const auto &line : lines) {
      m_codes.emplace_back(line);
    }
  }

  std::size_t minNumberOfPrinterInstructions() const {
    auto nb_instructions = std::size_t{0};
    for (const auto &code : m_codes) {
      nb_instructions += code.minNumberOfPrinterInstructions();
    }
    return nb_instructions;
  }

  std::size_t minNumberOfPrinterInstructionsNoNewLines() const {
    auto code_str = std::string{};
    for (const auto &code : m_codes) {
      code_str += code.str();
    }
    const auto code = Barcode{code_str};
    return code.minNumberOfPrinterInstructions();
  }

private:
  std::vector<Barcode> m_codes;
};

} // namespace puzzle_2026_04

namespace aoc {

Result solver_2026_04(const std::string &input) {
  const auto codes = puzzle_2026_04::Barcodes(input);
  auto res = Result();
  res.part_one_solution =
      std::to_string(codes.minNumberOfPrinterInstructions());
  res.part_two_solution =
      std::to_string(codes.minNumberOfPrinterInstructionsNoNewLines());
  return res;
}

} // namespace aoc
