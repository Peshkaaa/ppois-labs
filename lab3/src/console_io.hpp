#pragma once

#include <string>
#include <vector>

#include "exceptions.hpp"

namespace cli {

struct InputEnded {};

std::string trim(const std::string& value);
bool parseNumber(const std::string& input, double& result);
std::string formatNumber(double value, int precision = 2);

template <typename T>
T& atIndex(std::vector<T>& items, int number, const std::string& what) {
    if (number < 1 || number > static_cast<int>(items.size())) {
        throw InvalidDataException(what + " не найден: " + std::to_string(number));
    }
    return items[static_cast<std::size_t>(number - 1)];
}

std::string askText(const std::string& prompt);
int askInt(const std::string& prompt);
int askIndex(const std::string& prompt, int count);
double askNumber(const std::string& prompt);

}  // namespace cli
