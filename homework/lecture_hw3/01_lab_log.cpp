// Дополнительная команда best выводит запись с наибольшим баллом.
// При равенстве баллов берётся первая запись. Пустой журнал вызывает StateError.

#include "command_input.hpp"

#include <algorithm>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

class LabError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ParseError : public LabError {
public:
    using LabError::LabError;
};

class RangeError : public LabError {
public:
    using LabError::LabError;
};

class StateError : public LabError {
public:
    using LabError::LabError;
};

struct Entry {
    int id;
    int score;
};

void add(std::vector<Entry>& journal, std::istream& arguments) {
    int id;
    std::string scoreToken;
    if (!readArguments(arguments, id, scoreToken)) {
        throw ParseError("expected add id score");
    }

    int score = 0;
    const auto error = parseInteger(scoreToken, score);
    if (error == std::errc::invalid_argument) {
        throw ParseError("expected an integer score");
    }
    if (error == std::errc::result_out_of_range || score < 0 || score > 10) {
        throw RangeError("score out of range");
    }
    journal.push_back({id, score});
}

void undo(std::vector<Entry>& journal) {
    if (journal.empty()) {
        throw StateError("nothing to undo");
    }
    journal.pop_back();
}

void list(const std::vector<Entry>& journal) {
    if (journal.empty()) {
        std::cout << "(empty)\n";
        return;
    }

    const char* separator = "";
    for (const Entry& entry : journal) {
        std::cout << separator << entry.id << ':' << entry.score;
        separator = " ";
    }
    std::cout << '\n';
}

void best(const std::vector<Entry>& journal) {
    if (journal.empty()) {
        throw StateError("no entries");
    }

    const auto entry = std::max_element(journal.begin(), journal.end(),
        [](const Entry& left, const Entry& right) {
            return left.score < right.score;
        });
    std::cout << entry->id << ':' << entry->score << '\n';
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(0);
    std::cout.tie(0);

    std::vector<Entry> journal;
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream arguments(line);
        std::string command;
        if (!(arguments >> command)) {
            continue;
        }

        try {
            if (command == "add") {
                add(journal, arguments);
                continue;
            }

            if (command != "undo" && command != "list" &&
                command != "best" && command != "stop") {
                throw ParseError("unknown command");
            }
            if (!readArguments(arguments)) {
                throw ParseError("unexpected arguments");
            }

            if (command == "undo") {
                undo(journal);
            } else if (command == "list") {
                list(journal);
            } else if (command == "best") {
                best(journal);
            } else {
                break;
            }
        } catch (const LabError& error) {
            std::cout << "error: " << error.what() << '\n';
        }
    }
}
