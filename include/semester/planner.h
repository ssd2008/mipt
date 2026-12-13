#pragma once

#include <memory>
#include <vector>

#include "semester/event.h"
#include "semester/storage.h"

namespace semester {

class Planner final {
 public:
  explicit Planner(std::unique_ptr<Storage> storage,
                   Date current_date = today());

  void check_date(Date date) const;
  Id add(Details details);
  void edit(Id id, Details details);
  void remove(Id id);

  [[nodiscard]] Event get(Id id) const;
  [[nodiscard]] std::vector<Event> list(const Filter& filter = {}) const;
  [[nodiscard]] std::size_t size() const { return schedule_.events.size(); }

 private:
  void commit(Schedule&& next);

  std::unique_ptr<Storage> storage_;
  Interval<Date> allowed_dates_;
  Schedule schedule_;
};

}  // namespace semester
