#pragma once

#include <iosfwd>
#include <optional>
#include <string>
#include <string_view>

#include "semester/planner.h"

namespace semester {

class Console final {
 public:
  Console(Planner& planner, std::istream& input, std::ostream& output);
  void run(std::optional<Date> initial_week = std::nullopt);

 private:
  std::string ask(std::string_view prompt);
  template <typename Parser>
  auto read(std::string_view prompt, Parser parser);
  Details form(const Details* old = nullptr);
  void browse(std::optional<Interval<Date>> period);
  void show(const Filter& filter);
  void print_event(const Event& event);
  void add();
  void edit();
  void remove();
  void menu();

  Planner& planner_;
  std::istream& in_;
  std::ostream& out_;
};

}  // namespace semester
