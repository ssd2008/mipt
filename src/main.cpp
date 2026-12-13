#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <string_view>

#include "semester/console.h"
#include "semester/storage.h"

namespace {

void usage(std::ostream& out) {
  out << "Запуск: planner [--file ПУТЬ] [--week ДАТА]\n"
      << "По умолчанию используется semester.plan в текущей папке.\n"
      << "--week показывает выбранную неделю перед открытием меню.\n"
      << "Даты: ДД.ММ.ГГГГ или ГГГГ-ММ-ДД. Время: ЧЧ:ММ.\n";
}

}  // namespace

int main(int argc, char* argv[]) {
  std::filesystem::path file = "semester.plan";
  if (argc == 2 && (std::string_view{argv[1]} == "--help" ||
                    std::string_view{argv[1]} == "-h")) {
    usage(std::cout);
    return 0;
  }
  try {
    std::optional<semester::Date> initial_week;
    for (int i = 1; i < argc; i += 2) {
      const std::string_view flag{argv[i]};
      if (i + 1 >= argc || (flag != "--file" && flag != "--week")) {
        usage(std::cerr);
        return 2;
      }
      if (flag == "--file") {
        file = argv[i + 1];
      } else {
        initial_week = semester::parse_date(argv[i + 1]);
      }
    }

    semester::Planner planner(std::make_unique<semester::FileStorage>(file));
    std::cout << "Файл: " << file.string() << '\n';
    semester::Console console(planner, std::cin, std::cout);
    console.run(initial_week);
  } catch (const std::exception& error) {
    std::cerr << "Ошибка запуска (" << file.string() << "): " << error.what()
              << '\n';
    return 1;
  }
}
