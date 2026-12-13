#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "semester/console.h"
#include "semester/number.h"

namespace {

using namespace semester;
namespace fs = std::filesystem;

// В отличие от assert, проверки работают также в Release.
#define CHECK(condition)                                                    \
  do {                                                                      \
    if (!(condition)) {                                                     \
      throw std::runtime_error(std::string("Строка ") +                     \
                               std::to_string(__LINE__) + ": " #condition); \
    }                                                                       \
  } while (false)

template <typename Exception, typename Function>
void expect_error(Function action) {
  try {
    action();
  } catch (const Exception&) {
    return;
  }
  throw std::runtime_error("Ожидалось исключение.");
}

class Sandbox final {
 public:
  Sandbox() {
    if (!fs::create_directory(folder_)) {
      throw std::runtime_error("Не удалось создать тестовую папку.");
    }
  }

  ~Sandbox() {
    std::error_code ignored;
    fs::remove_all(folder_, ignored);
  }

  Sandbox(const Sandbox&) = delete;
  Sandbox& operator=(const Sandbox&) = delete;
  Sandbox(Sandbox&&) = delete;
  Sandbox& operator=(Sandbox&&) = delete;

  [[nodiscard]] fs::path file() const { return folder_ / "my schedule.plan"; }
  // Фиксируем дату для примеров, чтобы тесты работали в любом учебном году.
  [[nodiscard]] Planner open(Date current = parse_date("13.12.2026")) const {
    return Planner(std::make_unique<FileStorage>(file()), current);
  }
  void write(const std::string& content) const {
    std::ofstream out(file(), std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out << content;
    out.close();
  }
  [[nodiscard]] std::string read() const {
    std::ifstream in(file(), std::ios::binary);
    return {std::istreambuf_iterator<char>{in},
            std::istreambuf_iterator<char>{}};
  }

 private:
  fs::path folder_ =
      fs::temp_directory_path() /
      ("semester-test-" + std::to_string(std::random_device{}()));
};

Details lesson(std::string date = "2026-12-16", std::string time = "09:00") {
  return {"Алгоритмы",      Type::Lesson,     parse_date(date),
          parse_time(time), Priority::Normal, "ГК 101"};
}

std::string run(Planner& planner, const std::string& keys) {
  std::istringstream input(keys);
  std::ostringstream output;
  Console(planner, input, output).run();
  return output.str();
}

void calendar() {
  CHECK(parse_date("29.02.2000") == parse_date("2000-02-29"));
  CHECK(format_date(parse_date("01.01.0001")) == "0001-01-01");
  CHECK(format_date(parse_date("31.12.9999")) == "9999-12-31");
  for (const auto* bad :
       {"", "1900-02-29", "2100-02-29", "31.04.2026", "2026-00-31",
        "0000-01-01", "2026-01-00", "01.13.2026", "2026/02/03", "2026-01-01a",
        "1.02.2026", "202x-12-01"}) {
    expect_error<std::invalid_argument>([&] { parse_date(bad); });
  }
}

void times() {
  for (int n = 0; n < 24 * 60; ++n) {
    CHECK(parse_time(format_time(Time{n})) == Time{n});
  }
  for (const auto* bad :
       {"24:00", "12:60", "03:4", "-1:00", "9:01", "25-01", ""}) {
    expect_error<std::invalid_argument>([&] { parse_time(bad); });
  }
}

void weeks() {
  const auto monday = parse_date("28.12.2026");
  const auto sunday = parse_date("03.01.2027");
  CHECK(weekday_name(monday) == "Пн");
  CHECK(weekday_name(sunday) == "Вс");
  for (auto d = monday; d <= sunday; d += std::chrono::days{1}) {
    const auto week = week_of(d);
    CHECK(week.first() == monday);
    CHECK(week.last() == sunday);
    CHECK(week.contains(d));
    CHECK(!week.contains(monday - std::chrono::days{1}));
    CHECK(!week.contains(sunday + std::chrono::days{1}));
  }
  expect_error<std::invalid_argument>(
      [&] { Interval<Date> reversed(sunday, monday); });
}

void strict_numbers() {
  CHECK(parse_number<Id>("42", "ID") == 42);
  CHECK(parse_number<Id>("18446744073709551615", "ID") ==
        std::numeric_limits<Id>::max());
  CHECK(parse_number<unsigned>("0007", "код") == 7);
  CHECK(parse_type("1") == Type::Lesson);
  CHECK(parse_type("2") == Type::Deadline);
  CHECK(parse_type("3") == Type::Exam);
  CHECK(parse_type("4") == Type::Personal);
  CHECK(parse_priority("1") == Priority::Low);
  CHECK(parse_priority("2") == Priority::Normal);
  CHECK(parse_priority("3") == Priority::High);
  expect_error<std::invalid_argument>([] { parse_type("5"); });
  expect_error<std::invalid_argument>([] { parse_priority("4"); });
  expect_error<std::invalid_argument>([] { parse_priority("257"); });
  expect_error<std::invalid_argument>([] { parse_type("4294967297"); });
  expect_error<std::invalid_argument>([] { parse_type("257"); });
  expect_error<std::invalid_argument>([] { parse_priority("0"); });
  for (const auto* bad :
       {"", " 1", "+2", "-2", "2.0", "4z", "18446744073709551616"}) {
    expect_error<std::invalid_argument>([&] { parse_number<Id>(bad, "ID"); });
  }
}

void round_trip() {
  Sandbox dir;
  Details task = lesson();
  task.title = R"(Разбор "графов" и C:\курс)";
  task.place = R"(Зал "А" \ секция 1)";
  task.type = Type::Personal;
  task.time.reset();
  task.priority = Priority::Low;
  {
    auto p = dir.open();
    CHECK(p.size() == 0);
    CHECK(!fs::exists(dir.file()));
    CHECK(p.add(lesson()) == 1);
    p.edit(1, task);
    CHECK(p.get(1).details == task);
  }
  {
    auto p = dir.open();
    CHECK(p.get(1).details == task);
    p.remove(1);
    CHECK(p.list().empty());
  }
  auto p = dir.open();
  CHECK(p.size() == 0);
  CHECK(p.add(lesson()) == 2);
  CHECK(dir.open().get(2).details == lesson());
}

void filter_and_order() {
  Sandbox dir;
  auto p = dir.open();
  auto deadline = lesson("2026-12-20", "23:59");
  deadline.type = Type::Deadline;
  deadline.priority = Priority::High;
  p.add(deadline);                       // 1, воскресенье
  p.add(lesson("2026-12-14"));           // 2, понедельник
  p.add(lesson("2026-12-14"));           // 3, то же время
  p.add(lesson("2026-12-14", "00:00"));  // 4
  auto untimed = lesson("2026-12-14");
  untimed.time.reset();
  p.add(untimed);  // 5, без времени
  deadline.date = parse_date("2026-12-21");
  p.add(deadline);  // 6, следующая неделя
  deadline.date = parse_date("2026-12-16");
  deadline.priority = Priority::Low;
  p.add(deadline);  // 7, низкий приоритет

  Filter f;
  f.period = week_of(parse_date("16.12.2026"));
  const auto week = p.list(f);
  CHECK(week.size() == 6);
  const std::vector<Id> expected{5, 4, 2, 3, 7, 1};
  for (std::size_t i = 0; i < expected.size(); ++i) {
    CHECK(week[i].id == expected[i]);
  }
  f.type = Type::Deadline;
  CHECK(p.list(f).size() == 2);
  f.priority = Priority::High;
  CHECK(p.list(f).size() == 1);
  CHECK(p.list(f).front().id == 1);
  f.type = Type::Exam;
  CHECK(p.list(f).empty());
  f.type.reset();
  f.period.reset();
  CHECK(p.list(f).size() == 2);
  CHECK(p.list().size() == 7);
}

void invalid_events() {
  Sandbox dir;
  auto p = dir.open();
  p.add(lesson());
  const auto original = dir.read();
  for (const auto* title : {"", "   ", "a\nb", "x\ty", "x\x1b[31m"}) {
    auto event = lesson();
    event.title = title;
    expect_error<std::invalid_argument>([&] { p.edit(1, event); });
  }
  auto event = lesson();
  event.time = Time{-1};
  expect_error<std::invalid_argument>([&] { p.add(event); });
  event.time = Time{1440};
  expect_error<std::invalid_argument>([&] { p.add(event); });
  event = lesson();
  event.type = static_cast<Type>(5);
  expect_error<std::invalid_argument>([&] { p.add(event); });
  event = lesson();
  event.priority = static_cast<Priority>(0);
  expect_error<std::invalid_argument>([&] { p.add(event); });
  expect_error<std::invalid_argument>([&] { p.remove(45); });
  expect_error<std::invalid_argument>([&] { p.edit(45, lesson()); });
  expect_error<std::invalid_argument>([&] { (void)p.get(0); });
  CHECK(dir.read() == original);
  CHECK(p.get(1).details == lesson());
}

void bad_files() {
  Sandbox dir;
  const std::string row = "1 2026-12-14 09:00 1 2 \"A\" \"B\"\n";
  const std::string header = "SEMESTER 1 2 1\n";
  const std::vector<std::string> broken{
      "",
      "SEMESTER 2 1 0\n",
      "SEMESTER 1 0 0\n",
      "SEMESTER 1 -2 0\n",
      "SEMESTER 1 1 0 extra\n",
      "SEMESTER 1 1 1\n" + row,
      header,
      header + "1\n",
      "SEMESTER 1 2 2\n" + row + row,
      header + "1 2026-02-30 09:00 1 2 \"A\" \"B\"\n",
      header + "1 2026-12-14 09:00 7 2 \"A\" \"B\"\n",
      header + "1 2026-12-14 09:00 1 2 \"A\" \"B\n",
      header + "1 2026-12-14 09:00 1 2 A B\n",
      header + "1 2026-12-14 09:00 1 2 \"A\" \"B\" junk\n",
      header + "0 2026-12-14 - 1 2 \"A\" \"B\"\n",
      header + "1 2026-12-14 09:00 1 2 \"\" \"B\"\n"};
  for (const auto& data : broken) {
    dir.write(data);
    expect_error<std::exception>([&] { (void)dir.open(); });
    CHECK(dir.read() == data);
  }
  dir.write("SEMESTER 1 2 1\r\n1 2026-12-14 - 4 3 \"A\" \"\"\r\n");
  CHECK(dir.open().get(1).details.title == "A");
}

void stable_ids() {
  Sandbox dir;
  dir.write("SEMESTER 1 " + std::to_string(std::numeric_limits<Id>::max()) +
            " 0\n");
  auto p = dir.open();
  expect_error<std::overflow_error>([&] { p.add(lesson()); });
  CHECK(p.size() == 0);
}

void concurrent_edits() {
  Sandbox dir;
  auto first = dir.open();
  auto second = dir.open();
  first.add(lesson());
  expect_error<std::runtime_error>([&] { second.add(lesson()); });
  CHECK(second.list().empty());
  CHECK(dir.open().size() == 1);
  CHECK(!fs::exists(dir.file().string() + ".saving"));
  dir.write("неожиданные данные");
  expect_error<std::runtime_error>([&] { first.remove(1); });
  CHECK(first.size() == 1);
  CHECK(dir.read() == "неожиданные данные");
}

void occupied_file() {
  Sandbox dir;
  auto p = dir.open();
  p.add(lesson());
  const auto previous = dir.read();
  const auto lock = dir.file().string() + ".saving";
  fs::create_directory(lock);
  expect_error<std::runtime_error>([&] { p.remove(1); });
  CHECK(p.get(1).details == lesson());
  CHECK(dir.read() == previous);
  CHECK(fs::exists(lock));
  fs::remove(lock);
  CHECK(p.add(lesson()) == 2);
}

class FailingStorage final : public Storage {
 public:
  Schedule load() const override { return {2, {{1, lesson()}}}; }
  void save(const Schedule&, const Schedule&) override {
    throw std::runtime_error("Запись невозможна.");
  }
};

void failed_writes() {
  expect_error<std::invalid_argument>([] { Planner p(nullptr); });
  Planner p(std::make_unique<FailingStorage>(), parse_date("13.12.2026"));
  expect_error<std::runtime_error>([&] { p.add(lesson()); });
  expect_error<std::runtime_error>([&] { p.edit(1, lesson("20.12.2026")); });
  expect_error<std::runtime_error>([&] { p.remove(1); });
  CHECK(p.size() == 1);
  CHECK(p.get(1).details == lesson());
}

void console_scenario() {
  Sandbox dir;
  auto p = dir.open();
  const auto output = run(p,
                          "oops\n4\n \n Экзамен по C++ \n8\n3\n31.02.2026\n"
                          "16.12.2026\n24:05\n12:00\n9\n3\nГК 220\n"
                          "1\n16.12.2026\n3\n3\n"
                          "2\n20.12.2026\n\n\n0\n");
  CHECK(output.find("Найдено: 1") != std::string::npos);
  CHECK(output.find("2026-12-14") != std::string::npos);
  CHECK(output.find("2026-12-20") != std::string::npos);
  CHECK(output.find("Такой даты нет") != std::string::npos);
  CHECK(output.find("Экзамен по C++") != std::string::npos);
  CHECK(dir.open().size() == 1);
  const auto info = p.get(1).details;
  CHECK(info.type == Type::Exam);
  CHECK(info.title == "Экзамен по C++");
  CHECK(info.priority == Priority::High);
  CHECK(info.time == parse_time("12:00"));
  CHECK(info.place == "ГК 220");
  run(p, "5\n1\n\n\n2026-12-18\n-\n\n-\n6\n1\nнет\n0\n");
  const auto changed = dir.open().get(1).details;
  CHECK(changed.date == parse_date("18.12.2026"));
  CHECK(changed.title == info.title);
  CHECK(!changed.time && changed.place.empty());
  run(p, "6\n1\nда\n0\n");
  CHECK(dir.open().size() == 0);
}

void cancel_and_eof() {
  Sandbox dir;
  auto p = dir.open();
  run(p, "4\nЧтение\n4\n/\n4\nНезавершённый ввод\n");
  CHECK(!fs::exists(dir.file()));
  p.add(lesson());
  const auto original = dir.read();
  run(p, "5\n1\nИзменить\n1\n/\n6\n1\n");
  CHECK(dir.read() == original);
  CHECK(p.get(1).details == lesson());
}

void console_defaults() {
  Sandbox dir;
  const auto before = today();
  auto p = dir.open(before);
  run(p, "4\nСеминар\n\n\n\n\n\n0\n");
  const auto added = p.get(1).details;
  CHECK(added.date == before || added.date == today());
  CHECK(added.type == Type::Lesson);
  CHECK(added.priority == Priority::Normal);
  CHECK(!added.time && added.place.empty());
  const auto output = run(p, "5\n#1\n\n\n\n\n\n\n3\n0\n0\n3\n4\n\n0\n");
  CHECK(output.find("Нет изменений.") != std::string::npos);
  CHECK(output.find("Найдено: 1") != std::string::npos);
  CHECK(output.find("Подходящих событий нет.") != std::string::npos);
  CHECK(added == dir.open().get(1).details);
}

void initial_week() {
  Sandbox dir;
  auto p = dir.open();
  p.add(lesson("2026-12-13"));
  p.add(lesson("2026-12-14"));
  p.add(lesson("2026-12-20"));
  p.add(lesson("2026-12-21"));
  std::istringstream input("0\n");
  std::ostringstream output;
  Console(p, input, output).run(parse_date("16.12.2026"));
  const auto text = output.str();
  CHECK(text.find("Найдено: 2") != std::string::npos);
  CHECK(text.find("#1") == std::string::npos);
  CHECK(text.find("#2") != std::string::npos);
  CHECK(text.find("#3") != std::string::npos);
  CHECK(text.find("#4") == std::string::npos);
}

void custom_period() {
  Sandbox dir;
  auto p = dir.open();
  p.add(lesson("2026-12-13"));
  p.add(lesson("2026-12-14", "00:00"));
  p.add(lesson("2026-12-15"));
  p.add(lesson("2026-12-16", "23:59"));
  p.add(lesson("2026-12-17"));
  const auto original = dir.read();

  // Сначала вводим неверный конец периода. Повторно вводим только его.
  const auto output = run(p, "7\n14.12.2026\n13.12.2026\n16.12.2026\n\n\n0\n");
  CHECK(output.find("Конец интервала раньше начала") != std::string::npos);
  CHECK(output.find("Период 2026-12-14 — 2026-12-16") != std::string::npos);
  CHECK(output.find("Найдено: 3") != std::string::npos);
  CHECK(output.find("#1") == std::string::npos);
  CHECK(output.find("#2") < output.find("#3"));
  CHECK(output.find("#3") < output.find("#4"));
  CHECK(output.find("#4") != std::string::npos);
  CHECK(output.find("#5") == std::string::npos);
  CHECK(output.find('\033') == std::string::npos);

  const auto single = run(p, "7\n15.12.2026\n15.12.2026\n1\n2\n0\n");
  CHECK(single.find("Найдено: 1") != std::string::npos);
  CHECK(single.find("#3") != std::string::npos);
  const auto empty = run(p, "7\n14.12.2026\n16.12.2026\n2\n3\n0\n");
  CHECK(empty.find("Подходящих событий нет.") != std::string::npos);
  run(p, "7\n14.12.2026\n/\n0\n");
  CHECK(dir.read() == original);
}

void period_across_years() {
  Sandbox dir;
  auto p = dir.open();
  p.add(lesson("2026-12-30"));
  p.add(lesson("2026-12-31"));
  p.add(lesson("2027-01-01"));
  p.add(lesson("2027-01-02"));
  Filter filter;
  filter.period =
      Interval<Date>{parse_date("31.12.2026"), parse_date("01.01.2027")};
  const auto events = p.list(filter);
  CHECK(events.size() == 2);
  CHECK(events[0].id == 2);
  CHECK(events[1].id == 3);
}

void change_all_fields() {
  Sandbox dir;
  auto p = dir.open();
  p.add(lesson());
  run(p, "5\n1\nСдать работу\n2\n21.12.2026\n23:59\n3\nОнлайн\n0\n");
  const Details expected{"Сдать работу",           Type::Deadline,
                         parse_date("21.12.2026"), parse_time("23:59"),
                         Priority::High,           "Онлайн"};
  CHECK(dir.open().get(1).details == expected);
  Filter filter;
  filter.period = week_of(parse_date("2026-12-16"));
  CHECK(p.list(filter).empty());
  filter.period = week_of(expected.date);
  CHECK(p.list(filter).size() == 1);
}

void academic_year() {
  auto dates = event_dates(parse_date("13.12.2026"));
  CHECK(dates.first() == parse_date("01.09.2026"));
  CHECK(dates.last() == parse_date("13.12.2036"));
  CHECK(event_dates(parse_date("01.01.2027")).first() == dates.first());
  CHECK(event_dates(parse_date("31.08.2027")).first() == dates.first());
  CHECK(event_dates(parse_date("01.09.2027")).first() ==
        parse_date("01.09.2027"));
  const auto leap = event_dates(parse_date("29.02.2028"));
  CHECK(leap.first() == parse_date("01.09.2027"));
  CHECK(leap.last() == parse_date("28.02.2038"));
}

void event_date_limits() {
  Sandbox dir;
  auto p = dir.open();
  auto task = lesson("01.09.2026");
  task.type = Type::Deadline;
  CHECK(p.add(task) == 1);
  task.date = parse_date("13.12.2036");
  CHECK(p.add(task) == 2);
  const auto original = dir.read();
  for (const auto* date : {"14.12.1726", "31.08.2026", "14.12.2036"}) {
    task.date = parse_date(date);
    expect_error<std::invalid_argument>([&] { p.add(task); });
    expect_error<std::invalid_argument>([&] { p.edit(1, task); });
  }
  CHECK(dir.read() == original);
  CHECK(p.get(1).details.date == parse_date("01.09.2026"));
  CHECK(p.add(lesson("29.02.2028")) == 3);
  p.edit(3, lesson("13.12.2036"));
  CHECK(dir.open().get(3).details.date == parse_date("13.12.2036"));
}

void old_events() {
  Sandbox dir;
  dir.write(
      "SEMESTER 1 3 2\n"
      "1 1726-12-14 - 2 3 \"Отчёт\" \"\"\n"
      "2 2025-09-01 - 1 2 \"Лекция\" \"\"\n");
  auto p = dir.open();
  CHECK(p.size() == 2);
  CHECK(p.get(1).details.date == parse_date("14.12.1726"));
  auto task = p.get(1).details;
  task.date = parse_date("14.12.2026");
  p.edit(1, task);
  p.remove(2);
  CHECK(dir.open().get(1).details == task);
  CHECK(dir.open().size() == 1);
}

void retry_date() {
  Sandbox dir;
  auto p = dir.open();
  const auto output = run(p,
                          "4\nОтчёт\n2\n14.12.1726\n01.09.2026\n"
                          "12:00\n3\nЛК\n0\n");
  CHECK(output.find("2026-09-01 по 2036-12-13") != std::string::npos);
  CHECK(p.get(1).details.date == parse_date("01.09.2026"));
  run(p, "5\n1\n\n\n14.12.2036\n13.12.2036\n\n\n\n0\n");
  const auto task = dir.open().get(1).details;
  CHECK(task.date == parse_date("13.12.2036"));
  CHECK(task.title == "Отчёт");
  CHECK(task.type == Type::Deadline);
  CHECK(task.time == parse_time("12:00"));
}

}  // namespace

int main() {
  const std::vector<std::pair<std::string, void (*)()>> tests{
      {"Календарные даты", calendar},
      {"Учебный год и десять лет вперёд", academic_year},
      {"Границы дат добавления и переноса", event_date_limits},
      {"Просмотр, перенос и удаление старых записей", old_events},
      {"Повторный ввод даты без потери полей", retry_date},
      {"Время в сутках", times},
      {"Неделя на стыке лет", weeks},
      {"Строгий разбор чисел", strict_numbers},
      {"Изменение, удаление и перезапуск", round_trip},
      {"Фильтры и хронология", filter_and_order},
      {"Отказ при неверных данных", invalid_events},
      {"Повреждённые файлы", bad_files},
      {"Переполнение ID", stable_ids},
      {"Изменения из другого процесса", concurrent_edits},
      {"Занятый файл", occupied_file},
      {"Отказ хранилища", failed_writes},
      {"Консольное меню", console_scenario},
      {"Отмена и конец ввода", cancel_and_eof},
      {"Поля по умолчанию и пустой результат", console_defaults},
      {"Стартовый показ недели", initial_week},
      {"Период от и до включительно", custom_period},
      {"Период на стыке лет", period_across_years},
      {"Перенос и редактирование всех полей", change_all_fields}};
  std::size_t passed = 0;
  for (const auto& [name, test] : tests) {
    try {
      test();
      ++passed;
      std::cout << "[OK] " << name << '\n';
    } catch (const std::exception& error) {
      std::cerr << "[FAIL] " << name << " — " << error.what() << '\n';
    }
  }
  std::cout << "Пройдено " << passed << " из " << tests.size() << '\n';
  return passed == tests.size() ? 0 : 1;
}
