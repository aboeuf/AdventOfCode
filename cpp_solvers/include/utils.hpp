#pragma once

#include <parsers.hpp>
#include <vector>

namespace aoc {

bool contains(const std::string &str, char c);
bool contains(const std::string &str, const std::string &pattern);

void contractWhiteSpaces(std::string &str);

bool isDigit(char c);

void remove(std::string &str, char pattern);
void remove(std::string &str, const std::string &pattern);

std::string repeatedString(const std::string &str, std::size_t n);

std::string computeMD5(const std::string &input);

class RegExMatches {
public:
  RegExMatches(const std::string &pattern, const std::string &str,
               std::size_t nb_expected_matches);

  std::size_t nbMatches() const;
  std::size_t nbExpectedMatches() const;
  const std::vector<std::string> &captured() const;
  explicit operator bool() const noexcept;
  const std::string &operator[](const std::size_t i) const;

private:
  std::size_t m_nb_expected_matches;
  std::vector<std::string> m_captured;
};

} // namespace aoc
