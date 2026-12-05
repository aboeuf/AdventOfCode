#pragma once

#include <stdexcept>

namespace aoc {

template <typename BaseFromInt, typename BaseToInt>
BaseToInt castBase(const BaseFromInt base) {
  const auto casted_base = static_cast<BaseToInt>(base);
  if (casted_base < BaseToInt{2}) {
    throw std::invalid_argument("base must be greater than one");
  }
  return casted_base;
}

template <typename ValueInt, typename BaseToInt>
ValueInt convertFromBase10(const ValueInt value, const BaseToInt base_to) {
  if (base_to == BaseToInt{10}) {
    return value;
  }
  const auto casted_base_to = castBase<BaseToInt, ValueInt>(base_to);
  auto remainder = value;
  auto result = ValueInt{0};
  auto power = ValueInt{1};
  while (remainder != ValueInt{0}) {
    result += power * (remainder % casted_base_to);
    remainder /= casted_base_to;
    power *= ValueInt{10};
  }
  return result;
}

template <typename ValueInt, typename BaseFromInt>
ValueInt convertToBase10(const ValueInt value, const BaseFromInt base_from) {
  if (base_from == BaseFromInt{10}) {
    return value;
  }
  const auto casted_base_from = castBase<BaseFromInt, ValueInt>(base_from);
  auto remainder = value;
  auto result = ValueInt{0};
  auto power = ValueInt{1};
  while (remainder != ValueInt{0}) {
    result += power * (remainder % ValueInt{10});
    remainder /= ValueInt{10};
    power *= casted_base_from;
  }
}

template <typename ValueInt, typename BaseFromInt, typename BaseToInt>
ValueInt convertBase(const ValueInt value, const BaseFromInt base_from,
                     const BaseToInt base_to) {
  if (base_from == BaseFromInt{10}) {
    return convertFromBase10<ValueInt, BaseToInt>(value, base_to);
  }
  const auto in_base_10 =
      convertToBase10<ValueInt, BaseFromInt>(value, base_from);
  if (base_to == BaseToInt{10}) {
    return in_base_10;
  }
  return convertFromBase10<ValueInt, BaseToInt>(in_base_10, base_to);
}

} // namespace aoc
