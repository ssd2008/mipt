// Ресурс — слот учебного принтера. Printer хранит флаг занятости, который
// проверяется после уничтожения стража. Дополнение setDuplex меняет режим печати
// во время захвата. При исключении released печатается перед error, а проверка
// флага после catch даёт free.

#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

class Printer {
public:
    explicit Printer(std::string name) : name_(std::move(name)) {}

    Printer(const Printer&) = delete;
    Printer& operator=(const Printer&) = delete;

    bool isBusy() const {
        return busy_;
    }

    bool isDuplex() const {
        return duplex_;
    }

private:
    friend class PrinterGuard;

    std::string name_;
    bool busy_ = false;
    bool duplex_ = false;
};

class PrinterGuard {
public:
    explicit PrinterGuard(Printer& printer) : printer_(printer) {
        if (printer_.busy_) {
            throw std::runtime_error("printer is busy");
        }
        std::cout << "acquired " << printer_.name_ << '\n';
        printer_.busy_ = true;
    }

    ~PrinterGuard() {
        printer_.busy_ = false;
        std::cout << "released " << printer_.name_ << '\n';
    }

    PrinterGuard(const PrinterGuard&) = delete;
    PrinterGuard& operator=(const PrinterGuard&) = delete;

    void use() const {
        if (printer_.busy_) {
            std::cout << "using " << printer_.name_ << '\n';
        }
    }

    void setDuplex(bool enabled) {
        printer_.duplex_ = enabled;
    }

private:
    Printer& printer_;
};

void printState(const Printer& printer) {
    std::cout << (printer.isBusy() ? "busy" : "free") << '\n';
}

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(0);
    std::cout.tie(0);

    Printer printer("lab-printer");
    {
        PrinterGuard guard(printer);
        guard.setDuplex(true);
        guard.use();
    }
    printState(printer);

    try {
        PrinterGuard guard(printer);
        throw std::runtime_error("simulated failure");
    } catch (const std::runtime_error& error) {
        std::cout << "error: " << error.what() << '\n';
    }
    printState(printer);
}
