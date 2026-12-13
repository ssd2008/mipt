#include "semester/planner.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <utility>

namespace semester {
namespace {

// Подходит как для чтения из const-контейнера, так и для правки копии.
template <typename Collection>
auto find_event(Collection& events, Id id) {
  auto it = std::find_if(events.begin(), events.end(),
                         [id](const Event& event) { return event.id == id; });
  if (it == events.end()) {
    throw std::invalid_argument("Событие с таким ID не найдено.");
  }
  return it;
}

template <typename T, typename Predicate>
std::vector<T> select_where(const std::vector<T>& items, Predicate predicate) {
  std::vector<T> result;
  std::copy_if(items.begin(), items.end(), std::back_inserter(result),
               predicate);
  return result;
}

bool earlier(const Event& left, const Event& right) {
  const auto& a = left.details;
  const auto& b = right.details;
  if (a.date != b.date) {
    return a.date < b.date;
  }
  if (a.time != b.time) {
    // Пустое время идёт раньше 00:00.
    return a.time < b.time;
  }
  return left.id < right.id;
}

}  // namespace

Planner::Planner(std::unique_ptr<Storage> storage, Date current_date)
    : storage_(std::move(storage)), allowed_dates_(event_dates(current_date)) {
  if (!storage_) {
    throw std::invalid_argument("Хранилище не задано.");
  }
  schedule_ = storage_->load();
  validate(schedule_);
}

// Старые записи можно открыть, перенести или удалить и в новом учебном году.
void Planner::check_date(Date date) const {
  if (!allowed_dates_.contains(date)) {
    throw std::invalid_argument(
        "Выберите дату с " + format_date(allowed_dates_.first()) + " по " +
        format_date(allowed_dates_.last()) + " включительно.");
  }
}

void Planner::commit(Schedule&& next) {
  // Сначала сохраняем снимок. Если запись не удалась, schedule_ не меняется.
  storage_->save(schedule_, next);
  schedule_ = std::move(next);
}

Id Planner::add(Details details) {
  validate(details);
  check_date(details.date);
  if (schedule_.next_id == std::numeric_limits<Id>::max()) {
    throw std::overflow_error("Закончились свободные ID.");
  }
  auto next = schedule_;
  const Id id = next.next_id++;
  next.events.push_back({id, std::move(details)});
  commit(std::move(next));
  return id;
}

void Planner::edit(Id id, Details details) {
  validate(details);
  check_date(details.date);
  auto next = schedule_;
  find_event(next.events, id)->details = std::move(details);
  commit(std::move(next));
}

void Planner::remove(Id id) {
  auto next = schedule_;
  next.events.erase(find_event(next.events, id));
  commit(std::move(next));
}

Event Planner::get(Id id) const { return *find_event(schedule_.events, id); }

std::vector<Event> Planner::list(const Filter& filter) const {
  auto result = select_where(schedule_.events, [&filter](const Event& event) {
    return filter.accepts(event);
  });
  std::sort(result.begin(), result.end(), earlier);
  return result;
}

}  // namespace semester
