#include "semester/calendar.h"

#include <array>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "semester/number.h"

namespace semester {
namespace {

unsigned digits(std::string_view text) {
  return parse_number<unsigned>(text, "дата или время");
}

}  // namespace

Date parse_date(std::string_view text) {
  unsigned y = 0;
  unsigned m = 0;
  unsigned d = 0;
  if (text.size() == 10 && text[4] == '-' && text[7] == '-') {
    y = digits(text.substr(0, 4));
    m = digits(text.substr(5, 2));
    d = digits(text.substr(8, 2));
  } else if (text.size() == 10 && text[2] == '.' && text[5] == '.') {
    d = digits(text.substr(0, 2));
    m = digits(text.substr(3, 2));
    y = digits(text.substr(6, 4));
  } else {
    throw std::invalid_argument(
        "Введите дату в формате ДД.ММ.ГГГГ или ГГГГ-ММ-ДД.");
  }

  const std::chrono::year_month_day result{
      std::chrono::year{static_cast<int>(y)}, std::chrono::month{m},
      std::chrono::day{d}};
  if (y == 0 || !result.ok()) {
    throw std::invalid_argument("Такой даты нет в календаре.");
  }
  return Date{result};
}

Time parse_time(std::string_view text) {
  if (text.size() != 5 || text[2] != ':') {
    throw std::invalid_argument("Введите время в формате ЧЧ:ММ.");
  }
  const auto hours = digits(text.substr(0, 2));
  const auto minutes = digits(text.substr(3, 2));
  if (hours > 23 || minutes > 59) {
    throw std::invalid_argument("Допустимое время от 00:00 до 23:59.");
  }
  return Time{hours * 60 + minutes};
}

std::string format_date(Date date) {
  const std::chrono::year_month_day day{date};
  std::ostringstream out;
  out << std::setfill('0') << std::setw(4) << int(day.year()) << '-'
      << std::setw(2) << unsigned(day.month()) << '-' << std::setw(2)
      << unsigned(day.day());
  return out.str();
}

std::string format_time(Time time) {
  std::ostringstream out;
  out << std::setfill('0') << std::setw(2) << time.count() / 60 << ':'
      << std::setw(2) << time.count() % 60;
  return out.str();
}

std::string_view weekday_name(Date date) {
  static constexpr std::array<std::string_view, 7> names{"Пн", "Вт", "Ср", "Чт",
                                                         "Пт", "Сб", "Вс"};
  return names[std::chrono::weekday{date}.iso_encoding() - 1];
}

Date today() {
  const auto timestamp = std::time(nullptr);
  const auto* local = std::localtime(&timestamp);
  if (!local) {
    throw std::runtime_error("Не удалось узнать местную дату.");
  }
  return Date{std::chrono::year{1900 + local->tm_year} / (local->tm_mon + 1) /
              local->tm_mday};
}

Interval<Date> week_of(Date date) {
  const auto offset = std::chrono::weekday{date}.iso_encoding() - 1;
  const auto monday = date - std::chrono::days{offset};
  return {monday, monday + std::chrono::days{6}};
}

Interval<Date> event_dates(Date current_date) {
  using namespace std::chrono;
  const year_month_day current{current_date};
  auto start_year = current.year();
  if (current.month() < September) {
    --start_year;
  }

  auto limit = current + years{10};
  if (!limit.ok()) {
    // Через десять лет вместо 29 февраля берём 28 февраля.
    limit = limit.year() / February / 28;
  }
  return {Date{start_year / September / 1}, Date{limit}};
}

}  // namespace semester
