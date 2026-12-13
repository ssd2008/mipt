#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "semester/calendar.h"

namespace semester {

using Id = std::uint64_t;

// Числовые коды входят в формат файла.
enum class Type { Lesson = 1, Deadline, Exam, Personal };
enum class Priority { Low = 1, Normal, High };

std::string_view label(Type type);
std::string_view label(Priority priority);

// Консоль и файл используют одни и те же числовые коды.
Type parse_type(std::string_view text);
Priority parse_priority(std::string_view text);

struct Details final {
  std::string title;
  Type type = Type::Lesson;
  Date date{};
  std::optional<Time> time;
  Priority priority = Priority::Normal;
  std::string place;

  bool operator==(const Details&) const = default;
};

struct Event final {
  Id id;
  Details details;

  bool operator==(const Event&) const = default;
};

struct Schedule final {
  Id next_id = 1;
  std::vector<Event> events;

  bool operator==(const Schedule&) const = default;
};

struct Filter final {
  std::optional<Interval<Date>> period;
  std::optional<Type> type;
  std::optional<Priority> priority;

  [[nodiscard]] bool accepts(const Event& event) const;
};

void validate(const Details& details);
void validate(const Schedule& schedule);

}  // namespace semester
