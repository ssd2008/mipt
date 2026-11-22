// PairValue требует, чтобы значение можно было переместить, вывести в ostream
// и сравнить через ==. Pair<std::vector<int>, int> не компилируется, поскольку
// для std::vector<int> нет оператора вывода в поток.
// Дополнение swapped() возвращает Pair<Second, First> из копий полей.
// Команда flip room i или flip course i печатает такую пару.

#include "command_input.hpp"

#include <concepts>
#include <cstddef>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

template <class Value>
concept PairValue = std::move_constructible<Value> &&
    requires(std::ostream& output, const Value& left, const Value& right) {
        { output << left } -> std::same_as<std::ostream&>;
        { left == right } -> std::convertible_to<bool>;
    };

template <PairValue First, PairValue Second>
class Pair {
public:
    First first;
    Second second;

    Pair(First firstValue, Second secondValue)
        : first(std::move(firstValue)), second(std::move(secondValue)) {}

    bool operator==(const Pair& other) const {
        return static_cast<bool>(first == other.first)
            && static_cast<bool>(second == other.second);
    }

    friend std::ostream& operator<<(std::ostream& output, const Pair& pair) {
        return output << '(' << pair.first << ", " << pair.second << ')';
    }

    Pair<Second, First> swapped() const
        requires std::copy_constructible<First> && std::copy_constructible<Second>
    {
        return Pair<Second, First>(second, first);
    }
};

template <class Entry>
void print(const std::vector<Entry>& journal) {
    const char* separator = "";
    for (const Entry& entry : journal) {
        std::cout << separator << entry;
        separator = " ";
    }
    std::cout << '\n';
}

template <class Entry>
const Entry& atIndex(const std::vector<Entry>& journal, long long index) {
    if (index < 0 || std::cmp_greater_equal(index, journal.size())) {
        throw std::out_of_range("invalid index");
    }
    return journal[static_cast<std::size_t>(index)];
}

template <class Entry>
void processJournal(std::vector<Entry>& journal, const std::string& command,
                    std::istream& arguments) {
    if (command == "put") {
        decltype(Entry::first) first;
        decltype(Entry::second) second;
        if (!readArguments(arguments, first, second)) {
            throw std::invalid_argument("expected two values");
        }
        journal.emplace_back(std::move(first), std::move(second));
    } else if (command == "print") {
        if (!readArguments(arguments)) {
            throw std::invalid_argument("unexpected arguments");
        }
        print(journal);
    } else if (command == "eq") {
        long long i;
        long long j;
        if (!readArguments(arguments, i, j)) {
            throw std::invalid_argument("expected two indices");
        }
        const bool equal = atIndex(journal, i) == atIndex(journal, j);
        std::cout << (equal ? "equal" : "not equal") << '\n';
    } else if (command == "flip") {
        long long index;
        if (!readArguments(arguments, index)) {
            throw std::invalid_argument("expected an index");
        }
        std::cout << atIndex(journal, index).swapped() << '\n';
    } else {
        throw std::invalid_argument("unknown command");
    }
}

void findRoom(const std::vector<Pair<std::string, int>>& rooms, const std::string& name) {
    for (const auto& pair : rooms) {
        if (pair.first == name) {
            std::cout << pair << '\n';
            return;
        }
    }
    throw std::out_of_range("student not found");
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(0);
    std::cout.tie(0);

    std::vector<Pair<std::string, int>> rooms;
    std::vector<Pair<int, std::string>> courses;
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

            std::string journal;
            if (!(arguments >> journal) || (journal != "room" && journal != "course")) {
                throw std::invalid_argument("expected room or course");
            }
            if (command == "find") {
                std::string name;
                if (journal != "room" || !readArguments(arguments, name)) {
                    throw std::invalid_argument("expected find room name");
                }
                findRoom(rooms, name);
            } else if (journal == "room") {
                processJournal(rooms, command, arguments);
            } else {
                processJournal(courses, command, arguments);
            }
        } catch (const std::logic_error& error) {
            std::cout << "error: " << error.what() << '\n';
        }
    }
}
