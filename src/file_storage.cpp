#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

#include "semester/number.h"
#include "semester/storage.h"

namespace semester {
namespace {

namespace fs = std::filesystem;

// Одна папка на файл. Создание папки одновременно резервирует право записи.
// Удаляем только собственный временный файл, даже при исключении.
class PendingWrite final {
 public:
  explicit PendingWrite(fs::path target) : folder_(std::move(target)) {
    folder_ += ".saving";
    file_ = folder_ / "new.plan";
    if (!fs::create_directory(folder_)) {
      throw std::runtime_error("Файл уже сохраняется. Проверьте папку " +
                               folder_.string());
    }
  }

  PendingWrite(const PendingWrite&) = delete;
  PendingWrite& operator=(const PendingWrite&) = delete;
  PendingWrite(PendingWrite&&) = delete;
  PendingWrite& operator=(PendingWrite&&) = delete;

  ~PendingWrite() {
    std::error_code ignored;
    fs::remove(file_, ignored);
    fs::remove(folder_, ignored);
  }

  [[nodiscard]] const fs::path& file() const { return file_; }

 private:
  fs::path folder_;
  fs::path file_;
};

std::string token(std::istream& in) {
  std::string word;
  if (!(in >> word)) {
    throw std::invalid_argument("Не хватает полей.");
  }
  return word;
}

std::string quoted_text(std::istream& in) {
  std::string text;
  in >> std::ws;
  if (in.peek() != '"' || !(in >> std::quoted(text))) {
    throw std::invalid_argument("Строка должна быть в кавычках.");
  }
  return text;
}

void check_end(std::istream& in) {
  in >> std::ws;
  if (!in.eof()) {
    throw std::invalid_argument("Лишние поля.");
  }
}

Event read_event(const std::string& line) {
  std::istringstream in(line);
  const auto id = parse_number<Id>(token(in), "ID");
  Details details;
  details.date = parse_date(token(in));
  const auto time = token(in);
  if (time != "-") {
    details.time = parse_time(time);
  }
  details.type = parse_type(token(in));
  details.priority = parse_priority(token(in));
  details.title = quoted_text(in);
  details.place = quoted_text(in);
  check_end(in);
  validate(details);
  return {id, std::move(details)};
}

Schedule read_schedule(std::istream& in) {
  std::string line;
  std::size_t line_number = 1;
  Schedule result;
  try {
    std::getline(in, line);
    std::istringstream header(line);
    if (token(header) != "SEMESTER" || token(header) != "1") {
      throw std::invalid_argument("Неизвестный формат расписания.");
    }
    result.next_id = parse_number<Id>(token(header), "следующий ID");
    const auto count =
        parse_number<std::size_t>(token(header), "число событий");
    check_end(header);
    while (std::getline(in, line)) {
      ++line_number;
      if (line.find_first_not_of(" \t\r") != std::string::npos) {
        result.events.push_back(read_event(line));
      }
    }
    if (result.events.size() != count) {
      throw std::invalid_argument("Число записей не совпадает с заголовком.");
    }
  } catch (const std::invalid_argument& error) {
    throw std::runtime_error("Ошибка чтения, строка " +
                             std::to_string(line_number) + ". " + error.what());
  }
  return result;
}

void write_schedule(std::ostream& out, const Schedule& schedule) {
  out << "SEMESTER 1 " << schedule.next_id << ' ' << schedule.events.size()
      << '\n';
  for (const auto& [id, info] : schedule.events) {
    out << id << ' ' << format_date(info.date) << ' '
        << (info.time ? format_time(*info.time) : "-") << ' '
        << static_cast<unsigned>(info.type) << ' '
        << static_cast<unsigned>(info.priority) << ' '
        << std::quoted(info.title) << ' ' << std::quoted(info.place) << '\n';
  }
}

}  // namespace

FileStorage::FileStorage(fs::path path) : path_(std::move(path)) {
  if (path_.empty()) {
    throw std::invalid_argument("Путь к расписанию пуст.");
  }
}

Schedule FileStorage::load() const {
  const auto status = fs::symlink_status(path_);
  if (!fs::exists(status)) {
    return {};
  }
  if (!fs::is_regular_file(status)) {
    throw std::runtime_error("Нужен обычный файл расписания: " +
                             path_.string());
  }

  std::ifstream in(path_);
  if (!in) {
    throw std::runtime_error("Не удалось открыть файл: " + path_.string());
  }
  in.exceptions(std::ios::badbit);
  return read_schedule(in);
}

void FileStorage::save(const Schedule& previous, const Schedule& next) {
  PendingWrite pending(path_);
  // Второй запущенный экземпляр мог сохранить изменения раньше нас.
  if (load() != previous) {
    throw std::runtime_error(
        "Расписание изменилось на диске. Перезапустите программу.");
  }
  std::ofstream out;
  out.exceptions(std::ios::badbit | std::ios::failbit);
  out.open(pending.file());
  write_schedule(out, next);
  out.close();
  fs::rename(pending.file(), path_);
}

}  // namespace semester
