#pragma once

#include <filesystem>

#include "semester/event.h"

namespace semester {

class Storage {
 public:
  Storage() = default;
  Storage(const Storage&) = delete;
  Storage& operator=(const Storage&) = delete;
  Storage(Storage&&) = default;
  Storage& operator=(Storage&&) = default;
  virtual ~Storage() = default;
  [[nodiscard]] virtual Schedule load() const = 0;

  virtual void save(const Schedule& previous, const Schedule& next) = 0;
};

class FileStorage final : public Storage {
 public:
  explicit FileStorage(std::filesystem::path path);
  [[nodiscard]] Schedule load() const override;
  void save(const Schedule& previous, const Schedule& next) override;

 private:
  std::filesystem::path path_;
};

}
