#include "semester/console.h"

#include <exception>
#include <iomanip>
#include <istream>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <utility>

#include "semester/number.h"

namespace semester {
namespace {

struct Cancelled final : std::exception {};
struct InputClosed final : std::exception {};

constexpr std::string_view kTypes =
    "1 Пара   2 Дедлайн   3 Экзамен   4 Личная задача";
constexpr std::string_view kPriorities = "1 Низкий   2 Обычный   3 Высокий";

std::string trim(const std::string& value) {
  const auto first = value.find_first_not_of(" \t\r");
  if (first == std::string::npos) {
    return {};
  }
  return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
}

std::optional<Type> type_filter(std::string_view text) {
  if (text.empty() || text == "0") {
    return std::nullopt;
  }
  return parse_type(text);
}

std::optional<Priority> priority_filter(std::string_view text) {
  if (text.empty() || text == "0") {
    return std::nullopt;
  }
  return parse_priority(text);
}

Date date_or_today(std::string_view text) {
  return text.empty() ? today() : parse_date(text);
}

Id parse_id(std::string_view text) {
  if (text.starts_with('#')) {
    text.remove_prefix(1);
  }
  const auto id = parse_number<Id>(text, "ID");
  if (id == 0) {
    throw std::invalid_argument("Введите положительный ID события.");
  }
  return id;
}

}  // namespace

Console::Console(Planner& planner, std::istream& input, std::ostream& output)
    : planner_(planner), in_(input), out_(output) {}

std::string Console::ask(std::string_view prompt) {
  out_ << prompt << " > " << std::flush;
  std::string line;
  if (!std::getline(in_, line)) {
    throw InputClosed{};
  }
  auto value = trim(line);
  if (value == "/") {
    throw Cancelled{};
  }
  return value;
}

// Ошибочный ответ повторяет только текущее поле.
template <typename Parser>
auto Console::read(std::string_view prompt, Parser parser) {
  while (true) {
    try {
      return parser(ask(prompt));
    } catch (const std::invalid_argument& error) {
      out_ << error.what() << '\n';
    }
  }
}

Details Console::form(const Details* old) {
  Details info;
  if (old) {
    info = *old;
    out_ << "Enter оставляет значение. Минус очищает время или место.\n";
  } else {
    info.date = today();
  }

  info.title =
      read(old ? "Название [оставить]" : "Название", [old](std::string text) {
        if (text.empty()) {
          if (!old) {
            throw std::invalid_argument("Введите название события.");
          }
          return old->title;
        }
        return text;
      });

  out_ << kTypes << '\n';
  info.type = read("Тип [" + std::string(label(info.type)) + "]",
                   [&](const std::string& s) {
                     return s.empty() ? info.type : parse_type(s);
                   });
  info.date = read("Дата ДД.ММ.ГГГГ [" + format_date(info.date) + "]",
                   [&](const std::string& s) {
                     const Date date = s.empty() ? info.date : parse_date(s);
                     planner_.check_date(date);
                     return date;
                   });
  const auto time = info.time ? format_time(*info.time) : "без времени";
  info.time = read("Время ЧЧ:ММ [" + time + "]",
                   [&](const std::string& s) -> std::optional<Time> {
                     if (s.empty()) {
                       return info.time;
                     }
                     if (s == "-") {
                       return std::nullopt;
                     }
                     return parse_time(s);
                   });

  out_ << kPriorities << '\n';
  info.priority = read("Приоритет [" + std::string(label(info.priority)) + "]",
                       [&](const std::string& s) {
                         return s.empty() ? info.priority : parse_priority(s);
                       });
  auto place =
      ask("Место [" + (info.place.empty() ? "не указано" : info.place) + "]");
  if (!place.empty()) {
    info.place = place == "-" ? "" : std::move(place);
  }
  return info;
}

void Console::print_event(const Event& event) {
  const auto& [id, info] = event;
  out_ << "  " << (info.time ? format_time(*info.time) : "--:--") << "  #"
       << std::left << std::setw(3) << id << std::right << ' ' << info.title
       << " · " << label(info.type) << " · ";
  out_ << label(info.priority) << " приоритет";
  if (!info.place.empty()) {
    out_ << " · " << info.place;
  }
  out_ << '\n';
}

void Console::browse(std::optional<Interval<Date>> period) {
  Filter filter;
  filter.period = period;
  out_ << kTypes << '\n';
  filter.type = read("Тип [Enter — все]", type_filter);
  out_ << kPriorities << '\n';
  filter.priority = read("Приоритет [Enter — все]", priority_filter);
  show(filter);
}

void Console::show(const Filter& filter) {
  const auto events = planner_.list(filter);
  out_ << '\n';
  if (!filter.period) {
    out_ << "Весь семестр";
  } else if (filter.period->first() == filter.period->last()) {
    out_ << "День " << format_date(filter.period->first());
  } else {
    const Date first = filter.period->first();
    const Date last = filter.period->last();
    const auto week = week_of(first);
    const bool full_week = first == week.first() && last == week.last();
    out_ << (full_week ? "Неделя " : "Период ") << format_date(first) << " — "
         << format_date(last);
  }
  if (filter.type) {
    out_ << "  ·  " << label(*filter.type);
  }
  if (filter.priority) {
    out_ << "  ·  " << label(*filter.priority) << " приоритет";
  }
  out_ << "  ·  Найдено: " << events.size() << '\n';
  if (events.empty()) {
    out_ << "Подходящих событий нет.\n";
  }
  std::optional<Date> last;
  for (const auto& event : events) {
    if (last != event.details.date) {
      last = event.details.date;
      out_ << weekday_name(*last) << "  " << format_date(*last) << '\n';
    }
    print_event(event);
  }
}

void Console::add() {
  out_ << "Новое событие" << '\n';
  const Id id = planner_.add(form());
  out_ << "Сохранено событие #" << id << ".\n";
}

void Console::edit() {
  const auto current = planner_.get(read("ID для изменения", parse_id));
  out_ << format_date(current.details.date) << '\n';
  print_event(current);
  auto details = form(&current.details);
  if (details == current.details) {
    out_ << "Нет изменений.\n";
    return;
  }
  planner_.edit(current.id, std::move(details));
  out_ << "Изменения сохранены.\n";
}

void Console::remove() {
  const auto current = planner_.get(read("ID для удаления", parse_id));
  out_ << format_date(current.details.date) << '\n';
  print_event(current);
  const auto answer = ask("Удалить событие? [да/нет, Enter — нет]");
  if (answer == "да" || answer == "Да" || answer == "ДА" || answer == "y" ||
      answer == "Y") {
    planner_.remove(current.id);
    out_ << "Событие удалено.\n";
  } else {
    out_ << "Удаление отменено.\n";
  }
}

void Console::menu() {
  out_ << "\n1  День      2  Неделя     3  Все события   7  Период\n"
       << "4  Добавить  5  Изменить   6  Удалить       0  Выход\n";
}

void Console::run(std::optional<Date> initial_week) {
  out_
      << "ПЛАНИРОВЩИК СЕМЕСТРА  ·  " << format_date(today())
      << "  ·  Событий: " << planner_.size()
      << "\nАвтосохранение включено. Enter — значение в скобках, / — отмена.\n";
  if (initial_week) {
    Filter filter;
    filter.period = week_of(*initial_week);
    show(filter);
  } else if (planner_.size() == 0) {
    out_ << "Чтобы создать первое событие, выберите 4.\n";
  }
  while (true) {
    try {
      menu();
      const auto action = parse_number<unsigned>(ask("Выбор"), "меню");
      switch (action) {
        case 0:
          return;
        case 1: {
          const auto day = read("Дата ДД.ММ.ГГГГ [сегодня]", date_or_today);
          browse(Interval<Date>{day, day});
          break;
        }
        case 2: {
          const auto day =
              read("Любая дата недели ДД.ММ.ГГГГ [сегодня]", date_or_today);
          browse(week_of(day));
          break;
        }
        case 3:
          browse(std::nullopt);
          break;
        case 4:
          add();
          break;
        case 5:
          edit();
          break;
        case 6:
          remove();
          break;
        case 7: {
          const Date first = read("От ДД.ММ.ГГГГ", parse_date);
          const auto period = read(
              "До ДД.ММ.ГГГГ включительно", [first](const std::string& text) {
                return Interval<Date>{first, parse_date(text)};
              });
          browse(period);
          break;
        }
        default:
          out_ << "Выберите действие от 0 до 7.\n";
      }
    } catch (const InputClosed&) {
      out_ << '\n';
      return;
    } catch (const Cancelled&) {
      out_ << "Действие отменено.\n";
    } catch (const std::exception& error) {
      out_ << "Ошибка: " << error.what() << '\n';
    }
  }
}

}  // namespace semester
