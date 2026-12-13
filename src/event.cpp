#include "semester/event.h"

#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <unordered_set>

#include "semester/number.h"

namespace semester {
namespace {

template <typename T>
bool matches(const std::optional<T>& criterion, const T& value) {
  return !criterion || *criterion == value;
}

bool has_control_characters(std::string_view text) {
  return std::any_of(text.begin(), text.end(),
                     [](unsigned char c) { return c < ' ' || c == 127; });
}

}  // namespace

Type parse_type(std::string_view text) {
  switch (parse_number<unsigned>(text, "тип")) {
    case 1:
      return Type::Lesson;
    case 2:
      return Type::Deadline;
    case 3:
      return Type::Exam;
    case 4:
      return Type::Personal;
    default:
      throw std::invalid_argument("Выберите тип от 1 до 4.");
  }
}

Priority parse_priority(std::string_view text) {
  switch (parse_number<unsigned>(text, "приоритет")) {
    case 1:
      return Priority::Low;
    case 2:
      return Priority::Normal;
    case 3:
      return Priority::High;
    default:
      throw std::invalid_argument("Выберите приоритет от 1 до 3.");
  }
}

std::string_view label(Type type) {
  switch (type) {
    case Type::Lesson:
      return "Пара";
    case Type::Deadline:
      return "Дедлайн";
    case Type::Exam:
      return "Экзамен";
    case Type::Personal:
      return "Личная задача";
  }
  throw std::invalid_argument("Выберите тип от 1 до 4.");
}

std::string_view label(Priority priority) {
  switch (priority) {
    case Priority::Low:
      return "низкий";
    case Priority::Normal:
      return "обычный";
    case Priority::High:
      return "высокий";
  }
  throw std::invalid_argument("Выберите приоритет от 1 до 3.");
}

bool Filter::accepts(const Event& event) const {
  const auto& info = event.details;
  return (!period || period->contains(info.date)) && matches(type, info.type) &&
         matches(priority, info.priority);
}

void validate(const Details& details) {
  if (details.title.find_first_not_of(' ') == std::string::npos) {
    throw std::invalid_argument("Введите название события.");
  }
  if (has_control_characters(details.title) ||
      has_control_characters(details.place)) {
    throw std::invalid_argument(
        "Название и место должны занимать по одной строке.");
  }
  label(details.type);
  label(details.priority);
  using namespace std::chrono;
  static const Interval<Date> dates{Date{year{1} / January / 1},
                                    Date{year{9999} / December / 31}};
  static const Interval<Time> times{Time{0}, Time{24 * 60 - 1}};
  if (!dates.contains(details.date)) {
    throw std::invalid_argument("Год должен быть от 0001 до 9999.");
  }
  if (details.time && !times.contains(*details.time)) {
    throw std::invalid_argument("Время за пределами суток.");
  }
}

void validate(const Schedule& schedule) {
  if (schedule.next_id == 0) {
    throw std::invalid_argument("Неверный следующий ID.");
  }
  std::unordered_set<Id> ids;
  for (const auto& event : schedule.events) {
    if (event.id == 0 || event.id >= schedule.next_id ||
        !ids.insert(event.id).second) {
      throw std::invalid_argument("Неверный или повторный ID события.");
    }
    validate(event.details);
  }
}

}  // namespace semester
