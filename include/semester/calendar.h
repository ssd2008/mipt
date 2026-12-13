#pragma once

#include <chrono>
#include <stdexcept>
#include <string>
#include <string_view>

namespace semester {

// Календарный день без часового пояса. Время внутри дня хранится отдельно.
using Date = std::chrono::sys_days;
using Time = std::chrono::minutes;

template <typename T>
class Interval final {
 public:
  Interval(T first, T last) : first_(first), last_(last) {
    if (last_ < first_) {
      throw std::invalid_argument("Конец интервала раньше начала.");
    }
  }

  [[nodiscard]] bool contains(const T& value) const {
    return first_ <= value && value <= last_;
  }

  [[nodiscard]] T first() const { return first_; }
  [[nodiscard]] T last() const { return last_; }

 private:
  T first_;
  T last_;
};

Date parse_date(std::string_view text);
Time parse_time(std::string_view text);
std::string format_date(Date date);
std::string format_time(Time time);
std::string_view weekday_name(Date date);
Date today();
Interval<Date> week_of(Date date);
Interval<Date> event_dates(Date current_date);

}  // namespace semester
