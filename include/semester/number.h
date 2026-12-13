#pragma once

#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace semester {

// Читаем целое число по одной цифре. Для ID и для дат пределы разные.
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
    // Сначала проверяем, что value * 10 + digit поместится в T.
    if (value > (limit - digit) / 10) {
      throw std::invalid_argument("Слишком большое число в поле «" +
                                  std::string(field) + "».");
    }
    value = value * 10 + digit;
  }
  return value;
}

}  // namespace semester
