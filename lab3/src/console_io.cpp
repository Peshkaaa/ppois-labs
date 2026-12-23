#include "console_io.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace cli {

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin])) != 0) {
        ++begin;
    }
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1])) != 0) {
        --end;
    }
    return value.substr(begin, end - begin);
}

bool parseNumber(const std::string& input, double& result) {
    std::string text = trim(input);
    if (text.empty()) return false;
    std::replace(text.begin(), text.end(), ',', '.');
    char* end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || !std::isfinite(value)) return false;
    result = value;
    return true;
}

std::string formatNumber(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

std::string askText(const std::string& prompt) {
    std::cout << prompt << ": " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputEnded{};
    return trim(line);
}

int askInt(const std::string& prompt) {
    while (true) {
        const std::string text = askText(prompt);
        try {
            std::size_t consumed = 0;
            const int value = std::stoi(text, &consumed);
            if (consumed == text.size()) return value;
        } catch (const std::exception&) {
            // Ниже выводится понятное сообщение и ввод повторяется.
        }
        std::cout << "Ошибка: введите целое число.\n";
    }
}

int askIndex(const std::string& prompt, int count) {
    while (true) {
        const int value = askInt(prompt);
        if (value >= 1 && value <= count) return value;
        std::cout << "Ошибка: введите число от 1 до " << count << ".\n";
    }
}

double askNumber(const std::string& prompt) {
    while (true) {
        double value = 0;
        if (parseNumber(askText(prompt), value)) return value;
        std::cout << "Ошибка: введите число, например 120 или 12.5.\n";
    }
}

}  // namespace cli
