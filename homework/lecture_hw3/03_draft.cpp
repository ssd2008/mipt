// Копирующее присваивание использует copy-and-swap: временная копия и обмен.
// Перемещающее присваивание использует move-and-swap: временный объект
// забирает буфер источника, затем обменивается с получателем.
// При move a a этот обмен возвращает буфер в a, сохраняя текст.

#include "command_input.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

class Draft {
public:
    Draft() = default;

    ~Draft() {
        delete[] data_;
    }

    Draft(const Draft& other) {
        if (other.size_ != 0) {
            reserve(other.size_);
            std::copy_n(other.data_, other.size_, data_);
            size_ = other.size_;
        }
    }

    Draft& operator=(const Draft& other) {
        Draft copy(other);
        swap(copy);
        return *this;
    }

    Draft(Draft&& other) noexcept {
        swap(other);
    }

    Draft& operator=(Draft&& other) noexcept {
        Draft moved(std::move(other));
        swap(moved);
        return *this;
    }

    void append(const std::string& text) {
        if (text.empty()) {
            return;
        }

        if (text.size() > std::numeric_limits<std::size_t>::max() - size_) {
            throw std::length_error("draft is too large");
        }

        const std::size_t newSize = size_ + text.size();
        reserve(newSize);
        std::copy(text.begin(), text.end(), data_ + size_);
        size_ = newSize;
    }

    void clear() noexcept {
        size_ = 0;
    }

    friend std::ostream& operator<<(std::ostream& output, const Draft& draft) {
        if (draft.size_ == 0) {
            return output << "(empty)";
        }
        return output << std::string_view(draft.data_, draft.size_);
    }

private:
    char* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;

    void swap(Draft& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    void reserve(std::size_t required) {
        if (required <= capacity_) {
            return;
        }

        std::size_t newCapacity = required;
        if (capacity_ <= std::numeric_limits<std::size_t>::max() / 2) {
            newCapacity = std::max(required, 2 * capacity_);
        }

        char* newData = new char[newCapacity];
        if (size_ != 0) {
            std::copy_n(data_, size_, newData);
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    }
};

Draft& getDraft(std::map<std::string, Draft>& drafts, const std::string& name) {
    const auto entry = drafts.find(name);
    if (entry == drafts.end()) {
        throw std::out_of_range("unknown draft");
    }
    return entry->second;
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(0);
    std::cout.tie(0);

    std::map<std::string, Draft> drafts;
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream arguments(line);
        std::string command;
        if (!(arguments >> command)) {
            continue;
        }

        try {
            if (command == "quit") {
                if (!readArguments(arguments)) {
                    throw std::invalid_argument("unexpected arguments");
                }
                break;
            }

            std::string name;
            if (command == "new" || command == "show") {
                if (!readArguments(arguments, name)) {
                    throw std::invalid_argument("expected a draft name");
                }
                if (command == "new") {
                    drafts[name].clear();
                } else {
                    std::cout << getDraft(drafts, name) << '\n';
                }
            } else if (command == "append") {
                std::string text;
                if (!readArguments(arguments, name, text)) {
                    throw std::invalid_argument("expected append name text");
                }
                getDraft(drafts, name).append(text);
            } else if (command == "copy" || command == "move") {
                std::string sourceName;
                if (!readArguments(arguments, name, sourceName)) {
                    throw std::invalid_argument("expected destination and source");
                }
                Draft& destination = getDraft(drafts, name);
                Draft& source = getDraft(drafts, sourceName);
                if (command == "copy") {
                    destination = source;
                } else {
                    destination = std::move(source);
                }
            } else {
                throw std::invalid_argument("unknown command");
            }
        } catch (const std::exception& error) {
            std::cout << "error: " << error.what() << '\n';
        }
    }
}
