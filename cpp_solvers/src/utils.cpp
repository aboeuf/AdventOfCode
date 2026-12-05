#include <utils.hpp>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>

#include <boost/hash2/md5.hpp>

namespace aoc {

bool contains(const std::string &str, char c) {
  return std::any_of(std::cbegin(str), std::cend(str),
                     [&c](const char &_c) { return _c == c; });
}

bool contains(const std::string &str, const std::string &pattern) {
  return str.find(pattern) != std::string::npos;
}

void contractWhiteSpaces(std::string &str) {
  for (auto start_pos = 0u; start_pos < str.size();) {
    const auto found_pos = str.find("  ", start_pos);
    if (found_pos == std::string::npos) {
      return;
    }
    str.replace(found_pos, 2u, " ");
    start_pos = found_pos;
  }
}

bool isDigit(char c) {
  static constexpr auto digits = "0123456789";
  return contains(digits, c);
}

void remove(std::string &str, char pattern) {
  for (auto pos = 0u; pos < str.size();) {
    if (str[pos] == pattern) {
      str.erase(pos, 1u);
    } else {
      ++pos;
    }
  }
}

void remove(std::string &str, const std::string &pattern) {
  const auto n = pattern.size();
  for (auto start_pos = 0u; start_pos < str.size();) {
    const auto found_pos = str.find(pattern, start_pos);
    if (found_pos == std::string::npos) {
      return;
    }
    str.erase(found_pos, n);
    start_pos = found_pos;
  }
}

std::string repeatedString(const std::string &str, std::size_t n) {
  auto res = std::string{};
  for (auto i = 0u; i < n; ++i) {
    res += str;
  }
  return res;
}

std::string computeMD5(const std::string &input) {
  auto hasher = boost::hash2::md5_128{};
  hasher.update(input.data(), input.size());
  const auto digest = hasher.result();
  auto oss = std::ostringstream{};
  for (const auto byte : digest) {
    oss << std::hex << std::setw(2) << std::setfill('0')
        << static_cast<int>(byte);
  }
  return oss.str();
}

RegExMatches::RegExMatches(const std::string &pattern, const std::string &str,
                           std::size_t nb_expected_matches)
    : m_nb_expected_matches{nb_expected_matches} {
  auto regex_pattern = std::regex(pattern);
  auto matches = std::smatch{};
  if (std::regex_match(str, matches, regex_pattern) and matches.size() > 1u) {
    m_captured.reserve(matches.size() - 1u);
    for (auto i = 1u; i < matches.size(); ++i) {
      m_captured.emplace_back(std::move(matches[i]));
    }
  }
}

std::size_t RegExMatches::nbMatches() const { return m_captured.size(); }

std::size_t RegExMatches::nbExpectedMatches() const {
  return m_nb_expected_matches;
}

const std::vector<std::string> &RegExMatches::captured() const {
  return m_captured;
}

RegExMatches::operator bool() const noexcept {
  return m_captured.size() == m_nb_expected_matches;
}

const std::string &RegExMatches::operator[](const std::size_t i) const {
  return m_captured[i];
}

} // namespace aoc
