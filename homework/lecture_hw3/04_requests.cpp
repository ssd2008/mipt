// Дополнительная команда filter_priority k оставляет заявки с priority >= k.
// Лямбда захватывает порог k по значению.

#include "command_input.hpp"

#include <algorithm>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <vector>

struct Request {
    int id;
    int course;
    int priority;
};

class IsCourse {
public:
    explicit IsCourse(int course) : course_(course) {}

    bool operator()(const Request& request) const {
        return request.course == course_;
    }

private:
    int course_;
};

void keepRequests(std::vector<Request>& requests,
                  const std::function<bool(const Request&)>& keep) {
    std::erase_if(requests, [&keep](const Request& request) {
        return !keep(request);
    });
}

void print(const std::vector<Request>& requests) {
    if (requests.empty()) {
        std::cout << "(empty)\n";
        return;
    }

    const char* separator = "";
    for (const Request& request : requests) {
        std::cout << separator << request.id << ':' << request.course
                  << ':' << request.priority;
        separator = " ";
    }
    std::cout << '\n';
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(0);
    std::cout.tie(0);

    std::vector<Request> requests;
    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream arguments(line);
        std::string command;
        if (!(arguments >> command)) {
            continue;
        }

        try {
            if (command == "add") {
                Request request;
                if (!readArguments(arguments, request.id, request.course, request.priority)) {
                    throw std::invalid_argument("expected add id course priority");
                }
                requests.push_back(request);
            } else if (command == "filter_course") {
                int course;
                if (!readArguments(arguments, course)) {
                    throw std::invalid_argument("expected a course");
                }
                keepRequests(requests, IsCourse(course));
            } else if (command == "filter_priority") {
                int minimum;
                if (!readArguments(arguments, minimum)) {
                    throw std::invalid_argument("expected a minimum priority");
                }
                keepRequests(requests, [minimum](const Request& request) {
                    return request.priority >= minimum;
                });
            } else if (command == "sort_priority") {
                if (!readArguments(arguments)) {
                    throw std::invalid_argument("unexpected arguments");
                }
                std::stable_sort(requests.begin(), requests.end(),
                    [](const Request& left, const Request& right) {
                        return left.priority > right.priority;
                    });
            } else if (command == "print") {
                if (!readArguments(arguments)) {
                    throw std::invalid_argument("unexpected arguments");
                }
                print(requests);
            } else if (command == "quit") {
                if (!readArguments(arguments)) {
                    throw std::invalid_argument("unexpected arguments");
                }
                break;
            } else {
                throw std::invalid_argument("unknown command");
            }
        } catch (const std::invalid_argument& error) {
            std::cout << "error: " << error.what() << '\n';
        }
    }
}
