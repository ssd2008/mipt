#pragma once

#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace semester {

template <typename T>
T parse_number(std::string_view text, std::string_view field) {
  if (text.empty()) {
    throw std::invalid_argument("Заполните поле «" + std::string(field) + "».");
  }

  T value = 0;
  const T limit = std::numeric_limits<T>::max();
  for (char c : text) {
    if (c < '0' || c > '9') {
      throw std::invalid_argument("Нужны цифры в поле «" + std::string(field) +
                                  "».");
    }
    const T digit = static_cast<T>(c - '0');
    if (value > (limit - digit) / 10) {
      throw std::invalid_argument("Слишком большое число в поле «" +
                                  std::string(field) + "».");
    }
    value = value * 10 + digit;
  }
  return value;
}

}
